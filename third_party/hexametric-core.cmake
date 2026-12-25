cmake_minimum_required(VERSION 3.15)

set(HEXAMETRIC_CORE_REQUIRED_VERSION 0.2.0)

# Check that HexaMetric Core is installed in the system.
# This call cannot fail.
find_package(hexametric-core ${HEXAMETRIC_CORE_REQUIRED_VERSION} REQUIRED)
