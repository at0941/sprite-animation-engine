#!/bin/sh
set -eu

make tests/test_sae
./tests/test_sae
