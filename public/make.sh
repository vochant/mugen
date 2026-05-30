#!/bin/bash

make -f "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/Makefile" "$@"