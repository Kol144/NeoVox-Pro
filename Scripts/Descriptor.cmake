# SDK 3.8.1 emits optional trailing commas. Keep the metadata consumable
# by hosts that use strict JSON. All strings are constant plugin metadata.
file(READ "${DESCRIPTOR}" source)
string(REGEX REPLACE ",([ \t\r\n]*)(\\]|\\})" "\\1\\2" json "${source}")
string(JSON cid GET "${json}" Classes 0 CID)
string(JSON name GET "${json}" Classes 0 Name)
string(JSON version GET "${json}" Classes 0 Version)
string(JSON bundle_version GET "${json}" Version)
if(NOT cid STREQUAL "5FA9E812CC714507BA9BCE6173B8C30D" OR
   NOT name STREQUAL "NeoVox Pro" OR NOT version STREQUAL EXPECTED OR
   NOT bundle_version STREQUAL EXPECTED)
    message(FATAL_ERROR "Unexpected NeoVox Pro module metadata.")
endif()
file(WRITE "${DESCRIPTOR}" "${json}\n")
