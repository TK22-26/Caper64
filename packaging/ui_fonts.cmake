# Embed the same faces in the launcher's controller UI and the live game menu.
# A raw game process does not need a working directory or system font lookup.
function(caper_ui_font input output)
    set(path "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../launcher/assets/fonts/${input}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
    file(READ "${path}" bytes HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
    file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${output}" CONTENT "${bytes}" @ONLY)
endfunction()
caper_ui_font("CaperUI-Medium.ttf" "fredoka.inc")
caper_ui_font("CaperUI-Fallback.ttf" "caper_fallback.inc")
