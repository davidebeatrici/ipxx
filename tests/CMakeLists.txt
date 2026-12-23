# Part of ipxx. See LICENSE.

include(FetchContent)

# Header-only target. Disable its own tests and the install rules.
set(DOCTEST_WITH_TESTS OFF CACHE BOOL "" FORCE)
set(DOCTEST_WITH_MAIN_IN_STATIC_LIB OFF CACHE BOOL "" FORCE)
set(DOCTEST_NO_INSTALL ON CACHE BOOL "" FORCE)

FetchContent_Declare(doctest
	GIT_REPOSITORY "https://github.com/doctest/doctest"
	GIT_TAG "v2.5.3"
	GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(doctest)

list(APPEND TESTS
	"Address"
	"Endpoint"
	"Subnet"
)

foreach(TARGET IN LISTS TESTS)
	add_executable(${TARGET} "${TARGET}.cpp")

	target_link_libraries(${TARGET}
		PRIVATE
			ipxx::ipxx
			doctest::doctest
	)

	add_test(
		NAME ${TARGET}
		COMMAND $<TARGET_FILE:${TARGET}>
	)
endforeach()
