/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "MediaSource.h"
#include "ServiceBroker.h"
#include "TextureCache.h"
#include "URL.h"
#include "dbwrappers/test/DatabaseTestUtils.h"
#include "filesystem/File.h"
#include "imagefiles/ImageFileURL.h"
#include "jobs/JobManager.h"
#include "media/MediaSection.h"
#include "music/Album.h"
#include "music/Artist.h"
#include "music/Song.h"
#include "music/infoscanner/MusicInfoScanner.h"
#include "network/DNSNameCache.h"
#include "network/WebServer.h"
#include "network/httprequesthandler/HTTPVfsHandler.h"
#include "settings/MediaSourceSettings.h"
#include "settings/Settings.h"
#include "settings/SettingsComponent.h"
#include "test/TestUtils.h"
#include "utils/StringUtils.h"

#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

using namespace MUSIC_INFO;

namespace
{

constexpr auto DATABASE_NAME = "TestMusicInfoScannerArt";

class CTestMusicInfoScanner : public CMusicInfoScanner
{
public:
  using CMusicInfoScanner::AddAlbumArtwork;
  using CMusicInfoScanner::AddArtistArtwork;
  using CMusicInfoScanner::m_musicDatabase;
};

/*!
 * \brief Serves a folder over HTTP that holds a folder.jpg, and scans into a database of its own.
 */
class TestMusicInfoScannerArt : public testing::Test
{
protected:
  void SetUp() override
  {
    CServiceBroker::RegisterDNSNameCache(std::make_shared<CDNSNameCache>());

    // The scanner queues each thumb it finds for caching. A cancelled job manager drops the jobs.
    CServiceBroker::RegisterJobManager(std::make_shared<CJobManager>());
    CServiceBroker::GetJobManager()->CancelJobs();
    CServiceBroker::RegisterTextureCache(std::make_shared<CTextureCache>());

    const std::string directory{XBMC_REF_FILE_PATH("xbmc/music/test/testdata/thumbs")};
    CMediaSource source;
    source.strName = "Music Share";
    source.strPath = directory;
    source.vecPaths.push_back(directory);
    source.m_allowSharing = true;
    source.m_ignore = true;
    CMediaSourceSettings::GetInstance().AddShare(KODI::MEDIA::MediaSection::MUSIC, source);

    ASSERT_TRUE(m_webServer.Start(0, "", ""));
    m_webServer.RegisterRequestHandler(&m_vfsHandler);
    m_folder = StringUtils::Format("http://127.0.0.1:{}/vfs/{}/", m_webServer.GetPort(),
                                   CURL::Encode(directory));

    ASSERT_EQ(CDatabase::ConnectionState::STATE_CONNECTED,
              m_scanner.m_musicDatabase.Connect(DATABASE_NAME, TestDatabaseSettings(), true));
  }

  void TearDown() override
  {
    m_scanner.m_musicDatabase.Close();
    XFILE::CFile::Delete(TestDatabaseSettings().host + DATABASE_NAME + ".db");

    m_webServer.Stop();
    m_webServer.UnregisterRequestHandler(&m_vfsHandler);
    CMediaSourceSettings::GetInstance().Clear();

    CServiceBroker::UnregisterTextureCache();
    CServiceBroker::UnregisterJobManager();
    CServiceBroker::UnregisterDNSNameCache();
  }

  //! \brief Add an album with one song per file, each on a disc of its own.
  CAlbum AddAlbum(const std::vector<std::string>& files)
  {
    CAlbum album;
    album.strAlbum = "Test Album";
    for (const std::string& file : files)
    {
      const int disc = static_cast<int>(album.songs.size()) + 1;
      CSong song;
      song.strTitle = StringUtils::Format("Song {}", disc);
      song.strFileName = file;
      song.iTrack = (disc << 16) + 1;
      album.songs.push_back(song);
    }
    EXPECT_TRUE(m_scanner.m_musicDatabase.AddAlbum(album, -1));
    return album;
  }

  std::string m_folder;
  CTestMusicInfoScanner m_scanner;

private:
  CWebServer m_webServer;
  CHTTPVfsHandler m_vfsHandler;
};

} // namespace

TEST_F(TestMusicInfoScannerArt, FindsThumbAboveDiscFoldersOverHttp)
{
  CAlbum album = AddAlbum({m_folder + "CD1/01.mp3", m_folder + "CD2/01.mp3"});

  EXPECT_TRUE(m_scanner.AddAlbumArtwork(album));
  EXPECT_EQ(album.art["thumb"], m_folder + "folder.jpg");
}

TEST_F(TestMusicInfoScannerArt, PreferOnlineAlbumArtReplacesEmbeddedArtWithLocalThumbOverHttp)
{
  const std::string file{m_folder + "01.mp3"};
  CAlbum album = AddAlbum({file});
  album.art["thumb"] = IMAGE_FILES::URLFromFile(file, "music");

  const auto settings = CServiceBroker::GetSettingsComponent()->GetSettings();
  settings->SetBool(CSettings::SETTING_MUSICLIBRARY_PREFERONLINEALBUMART, true);
  EXPECT_TRUE(m_scanner.AddAlbumArtwork(album));
  settings->SetBool(CSettings::SETTING_MUSICLIBRARY_PREFERONLINEALBUMART, false);

  EXPECT_EQ(album.art["thumb"], m_folder + "folder.jpg");
}

TEST_F(TestMusicInfoScannerArt, FindsArtistThumbOverHttp)
{
  CArtist artist;
  artist.strArtist = "Test Artist";
  artist.idArtist = m_scanner.m_musicDatabase.AddArtist(artist.strArtist, "", "");
  ASSERT_GT(artist.idArtist, 0);

  EXPECT_TRUE(m_scanner.AddArtistArtwork(artist, m_folder));
  EXPECT_EQ(artist.art["thumb"], m_folder + "folder.jpg");
}
