# Script to create all demo data

# OUTPUT_DIR and BIN_FILE are passed by the demo target.

if(NOT DEFINED OUTPUT_DIR)
    message(FATAL_ERROR "OUTPUT_DIR must be defined")
endif()
if(NOT DEFINED BIN_FILE)
    message(FATAL_ERROR "BIN_FILE must be defined")
endif()

message(STATUS "Creating sample data in ${OUTPUT_DIR}")

# Create directories
file(MAKE_DIRECTORY ${OUTPUT_DIR}/tmp)
file(MAKE_DIRECTORY ${OUTPUT_DIR}/test1)

# Create random files in test1
execute_process(
    COMMAND bash -c "head -c $((RANDOM % 255 + 1)) </dev/urandom"
    OUTPUT_FILE ${OUTPUT_DIR}/test1/file1a.txt
)
execute_process(
    COMMAND bash -c "head -c $((RANDOM % 255 + 1)) </dev/urandom"
    OUTPUT_FILE ${OUTPUT_DIR}/test1/file1b.txt
)

# Create test2 directory and files
file(MAKE_DIRECTORY ${OUTPUT_DIR}/test2)
file(COPY ${BIN_FILE} DESTINATION ${OUTPUT_DIR}/test2)
file(RENAME ${OUTPUT_DIR}/test2/zc ${OUTPUT_DIR}/test2/test.bin)

execute_process(
    COMMAND bash -c "head -c $((RANDOM % 255 + 1)) </dev/urandom"
    OUTPUT_FILE ${OUTPUT_DIR}/test2/file2a.txt
)

file(WRITE ${OUTPUT_DIR}/test2/hello.txt "Hello World\n")

# Copy directories
file(COPY ${OUTPUT_DIR}/test1 DESTINATION ${OUTPUT_DIR}/test2)
file(COPY ${OUTPUT_DIR}/test1 DESTINATION ${OUTPUT_DIR}/test2)
file(RENAME ${OUTPUT_DIR}/test2/test1 ${OUTPUT_DIR}/test2/alpha)
file(COPY ${OUTPUT_DIR}/test1 DESTINATION ${OUTPUT_DIR}/test2)
file(RENAME ${OUTPUT_DIR}/test2/test1 ${OUTPUT_DIR}/test2/beta)

# Create large directory with numbered files
file(MAKE_DIRECTORY ${OUTPUT_DIR}/large)

foreach(i RANGE 1 255)
    # Format number with leading zeros (001, 002, etc.)
    if(i LESS 10)
        set(filename "00${i}.txt")
    elseif(i LESS 100)
        set(filename "0${i}.txt")
    else()
        set(filename "${i}.txt")
    endif()

    file(TOUCH ${OUTPUT_DIR}/large/${filename})
endforeach()

message(STATUS "Demo data creation complete")
