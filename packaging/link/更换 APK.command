#!/bin/bash
set -eu
here="$(cd -P "$(dirname "$0")" && pwd)"
exec "$here/apksim-link" --select
