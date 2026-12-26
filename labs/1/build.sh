#!/usr/bin/env bash

test -d ${TMPDIR:-.tmp} || mkdir -p ${TMPDIR:-.tmp}
TMPDIR=${TMPDIR:-.tmp} make
