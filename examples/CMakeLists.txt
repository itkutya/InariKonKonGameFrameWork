function(add_example TARGET_NAME SOURCE_FILE)
  file(GLOB_RECURSE ASSET_FILES CONFIGURE_DEPENDS
       "${CMAKE_SOURCE_DIR}/assets/*")

  add_executable(${TARGET_NAME} ${SOURCE_FILE})

  target_link_libraries(${TARGET_NAME} PRIVATE InariKonKon::InariKonKon)

  set_property(
    TARGET ${TARGET_NAME}
    APPEND
    PROPERTY LINK_DEPENDS "${ASSET_FILES}")

  add_custom_command(
    TARGET ${TARGET_NAME}
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/assets"
    COMMENT "Copying assets for ${TARGET_NAME}"
    VERBATIM)
endfunction()

add_example(ExampleApp ExampleApp.cpp)
add_example(TimeExample TimeExamples.cpp)
add_example(MathExample MathExamples.cpp)
add_example(UtilityExample UtilityExamples.cpp)
add_example(InputExample InputExamples.cpp)