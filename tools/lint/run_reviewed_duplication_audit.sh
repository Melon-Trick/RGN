#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."

python="${AUDIT_PYTHON:-build/duplication-tools-venv/bin/python}"
pmd="${PMD_HOME:-build/duplication-tools/pmd-bin-7.27.0}"
library="${LIBCLANG_LIBRARY:-/usr/lib/llvm-18/lib/libclang.so.1}"
commands="${COMPILE_COMMANDS:-build/native-dev/compile_commands.json}"
output="${1:-build/duplication-audit}"

"${python}" -m unittest discover -s tools/lint -p 'test_*.py'
"${python}" tools/lint/audit_method_duplication.py --output "${output}/methods"
"${python}" tools/lint/audit_cpp_parse_coverage.py \
  --methods-report "${output}/methods/report.json" --compile-commands "${commands}" \
  --library "${library}" --output "${output}/compiler.json"
"${python}" tools/lint/run_cpd_audit.py --pmd-home "${pmd}" --output "${output}/cpd"
"${python}" tools/lint/check_duplication_review.py --audit "${output}" --output "${output}/review.json"
bash tools/lint/run_duplication_audit.sh
