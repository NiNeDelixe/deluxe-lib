include(cmake/CPM.cmake)

# Done as a function so that updates to variables like
# CMAKE_CXX_FLAGS don't propagate out to other
# targets
function(deluxe_lib_setup_dependencies)

  # For each dependency, see if it's
  # already been provided to us by a parent project

  # if(NOT TARGET fmtlib::fmtlib)
  #   cpmaddpackage(
  #     NAME
  #     fmt
  #     GITHUB_REPOSITORY
  #     "fmtlib/fmt"
  #     GIT_TAG
  #     "12.1.0"
  #     SYSTEM
  #     YES)
  # endif()

  # if(NOT TARGET spdlog::spdlog)
  #   cpmaddpackage(
  #     NAME
  #     spdlog
  #     VERSION
  #     1.17.0
  #     GITHUB_REPOSITORY
  #     "gabime/spdlog"
  #     SYSTEM
  #     YES
  #     OPTIONS
  #     "SPDLOG_FMT_EXTERNAL ON")
  # endif()

  if(NOT TARGET Catch2::Catch2WithMain)
    cpmaddpackage(
      NAME
      Catch2
      VERSION
      3.12.0
      GITHUB_REPOSITORY
      "catchorg/Catch2"
      SYSTEM
      YES)
  endif()

  # if(NOT TARGET CLI11::CLI11)
  #   cpmaddpackage(
  #     NAME
  #     CLI11
  #     VERSION
  #     2.6.1
  #     GITHUB_REPOSITORY
  #     "CLIUtils/CLI11"
  #     SYSTEM
  #     YES)
  # endif()

  # if(NOT TARGET ftxui::screen)
  #   cpmaddpackage(
  #     NAME
  #     FTXUI
  #     VERSION
  #     6.1.9
  #     GITHUB_REPOSITORY
  #     "ArthurSonzogni/FTXUI"
  #     SYSTEM
  #     YES)
  # endif()

  # if(NOT TARGET tools::tools)
  #   cpmaddpackage(
  #     NAME
  #     tools
  #     GITHUB_REPOSITORY
  #     "lefticus/tools"
  #     GIT_TAG
  #     "main")
  # endif()

  if(NOT TARGET enet)
    cpmaddpackage(
      NAME
      enet
      VERSION
      2.7.0
      GITHUB_REPOSITORY
      "zpl-c/enet"
      SYSTEM
      YES)
  endif()

  if(NOT TARGET nlohmann_json)
    cpmaddpackage(
      NAME nlohmann_json
      VERSION 3.12.0
      GITHUB_REPOSITORY "nlohmann/json"
      SYSTEM YES
      #URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
    )
  endif()

  if(NOT TARGET cnl)
    cpmaddpackage(
      NAME cnl
      VERSION 1.1.2
      GITHUB_REPOSITORY "johnmcfarlane/cnl"
      SYSTEM YES
    )
  endif()
  

  # if(NOT TARGET ccache)
  #   cpmaddpackage(
  #     NAME
  #     ccache
  #     VERSION
  #     4.13.6
  #     GITHUB_REPOSITORY
  #     "ccache/ccache"
  #     SYSTEM
  #     YES)
  # endif()

endfunction()
