# Generates a shields.io endpoint badge from a gcovr JSON summary.

if(NOT DEFINED SUMMARY_FILE OR NOT DEFINED OUTPUT_FILE)
  message(FATAL_ERROR "SUMMARY_FILE and OUTPUT_FILE are required")
endif()

file(READ "${SUMMARY_FILE}" summary)
string(JSON lineCovered GET "${summary}" line_covered)
string(JSON lineTotal GET "${summary}" line_total)

if(lineTotal EQUAL 0)
  set(linePermille 0)
else()
  math(EXPR linePermille "(${lineCovered} * 1000 + ${lineTotal} / 2) / ${lineTotal}")
endif()
math(EXPR lineWhole "${linePermille} / 10")
math(EXPR lineFraction "${linePermille} % 10")
set(linePercent "${lineWhole}.${lineFraction}")

if(linePermille GREATER_EQUAL 900)
  set(color "brightgreen")
elseif(linePermille GREATER_EQUAL 800)
  set(color "green")
elseif(linePermille GREATER_EQUAL 700)
  set(color "yellowgreen")
elseif(linePermille GREATER_EQUAL 600)
  set(color "yellow")
elseif(linePermille GREATER_EQUAL 500)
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
