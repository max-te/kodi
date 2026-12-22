set(SOURCES TestGUIWindowMusicNav.cpp
            TestMusicDatabase.cpp
            TestMusicDatabaseGetResult.cpp
            TestMusicDatabaseInfoProvider.cpp
            TestMusicDbPaths.cpp
            TestMusicFileItemClassify.cpp
            TestMusicInfoTag.cpp
            TestMusicLibraryQuery.cpp)

if(TARGET ${APP_NAME_LC}::MicroHttpd)
  list(APPEND SOURCES TestMusicEmbeddedImageFileLoader.cpp
                      TestMusicInfoScannerArt.cpp)
endif()

core_add_test_library(music_test)
