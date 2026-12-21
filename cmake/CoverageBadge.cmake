# Generates a shields.io endpoint badge from a gcovr JSON summary.

if(NOT DEFINED SUMMARY_FILE OR NOT DEFINED OUTPUT_FILE)
  message(FATAL_ERROR "SUMMARY_FILE and OUTPUT_FILE are required")
endif()

file(READ "${SUMMARY_FILE}" summary)
string(JSON linePercent GET "${summary}" line_percent)

if(linePercent GREATER_EQUAL 90)
  set(color "brightgreen")
elseif(linePercent GREATER_EQUAL 80)
  set(color "green")
elseif(linePercent GREATER_EQUAL 70)
  set(color "yellowgreen")
elseif(linePercent GREATER_EQUAL 60)
  set(color "yellow")
elseif(linePercent GREATER_EQUAL 50)
  set(color "orange")
else()
  set(color "red")
endif()

file(WRITE "${OUTPUT_FILE}"
  "{\n"
  "  \"schemaVersion\": 1,\n"
  "  \"label\": \"coverage\",\n"
  "  \"message\": \"${linePercent}%\",\n"
  "  \"color\": \"${color}\"\n"
  "}\n"
)
