/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "MediaSource.h"
#include "ServiceBroker.h"
#include "URL.h"
#include "guilib/Texture.h"
#include "guilib/test/TestGUIStubs.h"
#include "imagefiles/ImageFileURL.h"
#include "media/MediaSection.h"
#include "music/MusicEmbeddedImageFileLoader.h"
#include "network/DNSNameCache.h"
#include "network/WebServer.h"
#include "network/httprequesthandler/HTTPVfsHandler.h"
#include "settings/MediaSourceSettings.h"
#include "test/TestUtils.h"
#include "utils/StringUtils.h"

#include <memory>
#include <string>

#include <gtest/gtest.h>

using namespace MUSIC_INFO;

namespace
{

class TestMusicEmbeddedImageFileLoader : public testing::Test
{
protected:
  void SetUp() override
  {
    m_previousWinSystem = CServiceBroker::GetWinSystem();
    CServiceBroker::RegisterWinSystem(&m_winSystem);
    CServiceBroker::RegisterDNSNameCache(std::make_shared<CDNSNameCache>());
  }

  void TearDown() override
  {
    CServiceBroker::UnregisterDNSNameCache();
    if (m_previousWinSystem)
      CServiceBroker::RegisterWinSystem(m_previousWinSystem);
    else
      CServiceBroker::UnregisterWinSystem();
  }

  static void ExpectEmbeddedCover(const std::string& musicFile)
  {
    const auto imageFile = IMAGE_FILES::CImageFileURL::FromFile(musicFile, "music");
    const auto texture = CMusicEmbeddedImageFileLoader().Load(imageFile);
    ASSERT_NE(texture, nullptr);
    EXPECT_EQ(texture->GetOriginalWidth(), 16u);
    EXPECT_EQ(texture->GetOriginalHeight(), 16u);
  }

  const std::string m_directory{XBMC_REF_FILE_PATH("xbmc/music/test/testdata/")};
  const std::string m_musicFile{m_directory + "embedded-art.mp3"};

private:
  //! Creating a texture asks the render system for its version and its maximum texture size.
  KODI::GUILIB::TEST::CTestWinSystem m_winSystem;
  CWinSystemBase* m_previousWinSystem{nullptr};
};

} // namespace

TEST_F(TestMusicEmbeddedImageFileLoader, LoadsFromLocalFile)
{
  ExpectEmbeddedCover(m_musicFile);
}

TEST_F(TestMusicEmbeddedImageFileLoader, LoadsFromHttpFile)
{
  CMediaSource source;
  source.strName = "Music Share";
  source.strPath = m_directory;
  source.vecPaths.push_back(m_directory);
  source.m_allowSharing = true;
  source.m_ignore = true;
  CMediaSourceSettings::GetInstance().AddShare(KODI::MEDIA::MediaSection::MUSIC, source);

  CWebServer webServer;
  CHTTPVfsHandler vfsHandler;
  ASSERT_TRUE(webServer.Start(0, "", ""));
  webServer.RegisterRequestHandler(&vfsHandler);

  ExpectEmbeddedCover(StringUtils::Format("http://127.0.0.1:{}/vfs/{}", webServer.GetPort(),
                                          CURL::Encode(m_musicFile)));

  webServer.Stop();
  webServer.UnregisterRequestHandler(&vfsHandler);
  CMediaSourceSettings::GetInstance().Clear();
}
