# toolkit_enable_warnings(<target>)
#
# Enables a strict set of compiler warnings for <target>. The options are PRIVATE: they apply to
# the target's own source files only and are not passed on to targets that link to it.
function(toolkit_enable_warnings target)
  if(MSVC)
    # /W4: high warning level. /permissive-: reject non-standard C++ that MSVC would accept.
    target_compile_options(${target} PRIVATE /W4 /permissive-)
  else()
    target_compile_options(
      ${target}
      PRIVATE -Wall
              -Wextra
              -Wpedantic # non-standard language extensions
              -Wshadow # a declaration hides another one with the same name
              -Wconversion # implicit conversions that can change a value
              -Wnon-virtual-dtor # a polymorphic class without a virtual destructor
              -Woverloaded-virtual) # a function hides a virtual function of its base class
  endif()
endfunction()
