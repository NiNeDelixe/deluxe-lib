function(deluxe_lib_copy_vscode_snippets)
  set(_deluxe_lib_snippets_source
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../.vscode/cpp.code-snippets")
  set(_deluxe_lib_snippets_destination
      "${CMAKE_SOURCE_DIR}/.vscode/cpp.code-snippets")

  file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/.vscode")
  configure_file(
    "${_deluxe_lib_snippets_source}"
    "${_deluxe_lib_snippets_destination}"
    COPYONLY)
endfunction()
