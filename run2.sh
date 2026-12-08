
cmake --build build && ctest --test-dir build --output-on-failure
./build/src/zero2prod &
curl --noproxy '*' http://127.0.0.1:8000/health_check
kill %1
