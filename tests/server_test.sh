# SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
#
# SPDX-License-Identifier: MIT

cd ../demobus
cargo build
RUST_LOG=trace ./target/debug/seanerbus &
sleep 2
cd ../build
ctest --output-on-failure
