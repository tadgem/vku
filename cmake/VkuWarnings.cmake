
function(vku_set_warnings_as_errors name)
    set_property(TARGET ${name} PROPERTY COMPILE_WARNING_AS_ERROR ON)
    if (MSVC)
        target_compile_options(${name} PRIVATE /W4 /WX)
    else ()
        target_compile_options(${name} PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Wno-missing-field-initializers
                -Werror
                -Wshadow
                -Wnon-virtual-dtor
                -Woverloaded-virtual
                -Wcast-align
                -Wnull-dereference
                -Wdouble-promotion
                -Wimplicit-fallthrough
                -Wformat=2
                -Wconversion
                -Wsign-conversion)
        if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_options(${name} PRIVATE -Werror=unused-result)
        endif ()
    endif ()
endfunction()

function(vku_suppress_warnings_as_errors_sources)
    if (MSVC)
        # /w is not supported as a compile option; use warning level 0.
        set_source_files_properties(${ARGN} PROPERTIES COMPILE_OPTIONS "/W0")
    else ()
        set_source_files_properties(${ARGN} PROPERTIES COMPILE_OPTIONS "-w")
    endif ()
endfunction()
