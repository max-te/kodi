/*
 *  Copyright (C) 2023 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "MusicEmbeddedImageFileLoader.h"

#include "FileItem.h"
#include "guilib/Texture.h"
#include "imagefiles/ImageFileURL.h"
#include "music/tags/ImusicInfoTagLoader.h"
#include "music/tags/MusicInfoTag.h"
#include "music/tags/MusicInfoTagLoaderFactory.h"
#include "utils/EmbeddedArt.h"
#include "utils/ItemProperties.h"
#include "utils/Variant.h"

using namespace MUSIC_INFO;

bool CMusicEmbeddedImageFileLoader::CanLoad(const std::string& specialType) const
{
  return specialType == "music";
}

namespace
{
bool GetEmbeddedThumb(const std::string& path, EmbeddedArt& art)
{
  CFileItem item(path, false);
  // CreateLoader() returns no loader for internet streams, and every http(s) path counts as one
  // unless this property is set. Embedded art is only recorded for files whose tags were read, so
  // this path is a file and not a stream.
  item.SetProperty(KODI::ITEM::PROPERTY::IS_HTTP_DIRECTORY, true);
  std::unique_ptr<IMusicInfoTagLoader> loader(CMusicInfoTagLoaderFactory::CreateLoader(item));
  CMusicInfoTag tag;
  if (loader)
    loader->Load(path, tag, &art);

  return !art.Empty();
}
} // namespace

std::unique_ptr<CTexture> CMusicEmbeddedImageFileLoader::Load(
    const IMAGE_FILES::CImageFileURL& imageFile) const
{
  EmbeddedArt art;
  if (GetEmbeddedThumb(imageFile.GetTargetFile(), art))
    return CTexture::LoadFromFileInMemory(art.m_data.data(), art.m_size, art.m_mime);
  return nullptr;
}
