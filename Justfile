[private]
default:
    @just --list

alias bd := build-debug
alias br := build-release
alias bs := build-sanitized
alias rd := run-debug
alias rr := run-release
alias rs := run-sanitized
alias td := test-debug
alias tr := test-release
alias ts := test-sanitized
alias bench := benchmark
alias pl := plot

build-debug:
    cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug \
        -DBUILD_TESTING=ON -DENABLE_SANITIZERS=OFF
    cmake --build build/debug

build-release:
    cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_TESTING=ON -DENABLE_SANITIZERS=OFF
    cmake --build build/release

build-sanitized:
    cmake -S . -B build/sanitized -DCMAKE_BUILD_TYPE=Debug \
        -DBUILD_TESTING=ON -DENABLE_SANITIZERS=ON
    cmake --build build/sanitized

run-debug: build-debug
    ./build/debug/avl_console

run-release: build-release
    ./build/release/avl_console

run-sanitized: build-sanitized
    ./build/sanitized/avl_console

test-debug: build-debug
    ctest --test-dir build/debug --output-on-failure

test-release: build-release
    ctest --test-dir build/release --output-on-failure

test-sanitized: build-sanitized
    ctest --test-dir build/sanitized --output-on-failure

benchmark: build-release
    ./build/release/avl_benchmark benchmarks/results/raw.csv

plot:
    if [ ! -x build/plot-env/bin/python ] || [ ! -f build/plot-env/.ready ] || [ benchmarks/requirements.txt -nt build/plot-env/.ready ]; then \
        python3 -m venv build/plot-env && \
        build/plot-env/bin/python -m pip install -r benchmarks/requirements.txt && \
        touch build/plot-env/.ready; \
    fi
    MPLCONFIGDIR=build/matplotlib build/plot-env/bin/python benchmarks/plot.py
