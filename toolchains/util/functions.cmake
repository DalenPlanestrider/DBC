if(NOT DBC_UTIL_FUNCTIONS)
    set(DBC_UTIL_FUNCTIONS 1)

    function(append_unique list_name value)
        set(found FALSE)
        foreach(item IN LISTS ${list_name})
            if(item STREQUAL "${value}")
                set(found TRUE)
                break()
            endif()
        endforeach()

        if(NOT found)
            list(APPEND ${list_name} "${value}")
            set(${list_name} "${${list_name}}" PARENT_SCOPE)  # Update the list in the parent scope
        endif()
    endfunction()
endif()