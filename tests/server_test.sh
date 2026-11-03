# SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
#
# SPDX-License-Identifier: MIT

cd ../seanerbroker
cargo build
RUST_LOG=trace ./target/debug/seanerbroker &
sleep 2
cd ../build
ctest --output-on-failure
