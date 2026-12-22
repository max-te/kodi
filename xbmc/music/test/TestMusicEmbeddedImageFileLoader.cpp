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
#include "imagefiles/ImageFileURL.h"
#include "music/MusicEmbeddedImageFileLoader.h"
#include "network/DNSNameCache.h"
#include "network/WebServer.h"
#include "network/httprequesthandler/HTTPVfsHandler.h"
#include "rendering/RenderSystem.h"
#include "settings/MediaSourceSettings.h"
#include "test/TestUtils.h"
#include "utils/StringUtils.h"
#include "windowing/WinSystem.h"

#include <memory>
#include <string>

#include <gtest/gtest.h>

using namespace MUSIC_INFO;

namespace
{

//! Creating a texture asks the render system for its version and its maximum texture size.
class CTestRenderSystem : public CRenderSystemBase
{
public:
  bool InitRenderSystem() override { return true; }
  bool DestroyRenderSystem() override { return true; }
  bool ResetRenderSystem(int width, int height) override { return true; }
  bool BeginRender() override { return true; }
  bool EndRender() override { return true; }
  void PresentRender(bool rendered, bool videoLayer) override {}
  bool ClearBuffers(KODI::UTILS::COLOR::Color color) override { return true; }
  bool IsExtSupported(const char* extension) const override { return false; }
  void SetViewPort(const CRect& viewPort) override {}
  void GetViewPort(CRect& viewPort) override {}
  void SetScissors(const CRect& rect) override {}
  void ResetScissors() override {}
  void CaptureStateBlock() override {}
  void ApplyStateBlock() override {}
  void SetCameraPosition(const CPoint& camera,
                         int screenWidth,
                         int screenHeight,
                         float stereoFactor) override
  {
  }
};

class CTestWinSystem : public CWinSystemBase
{
public:
  CRenderSystemBase* GetRenderSystem() override { return &m_renderSystem; }
  bool CreateNewWindow(const std::string& name, bool fullScreen, RESOLUTION_INFO& res) override
  {
    return true;
  }
  bool ResizeWindow(int newWidth, int newHeight, int newLeft, int newTop) override { return true; }
  bool SetFullScreen(bool fullScreen, RESOLUTION_INFO& res, bool blankOtherDisplays) override
  {
    return true;
  }
  void Register(IDispResource* resource) override {}
  void Unregister(IDispResource* resource) override {}

private:
  CTestRenderSystem m_renderSystem;
};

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
  CTestWinSystem m_winSystem;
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
  CMediaSourceSettings::GetInstance().AddShare("music", source);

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
