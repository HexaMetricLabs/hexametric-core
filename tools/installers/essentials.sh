#!/bin/sh
set -eu
apt-get update
apt-get install -y --no-install-recommends cmake ninja-build g++ liblua5.4-dev libgtest-dev
