This document lays out some useful information for the development of the SeanerBUS C++ bindings.

## Language standard

The SeanerBUS C++ API currently tries to adhere to C++11.

There is, however, no project wide standard on language standard, so if you have an interesting language feature from C++17 or beyond, feel free to use it.

## Exception usage

The SeanerBUS C++ API uses exceptions sparingly.

This is due to the following reasons:

- This C++ code is used by C code, which can not interface with exceptions.
- People do not handle exceptions correctly at all, leading to unhandled exceptions at all the wrong places. 
  The SEANERGYS solution at places need to ensure availability and robustness in software requires that errors are correctly dealt with.
- In Callbacks an error should be handed to the callback that is waiting for the completion of the operation. With an exception, however, it will travel up the callstack into the event loop.

The only exception, currently, is the constructor of `Connection` and related clases, because they are not called ever in callbacks. However strict use of a `try-catch` block around the constructor is still advised.

Instead of exceptions, error handling is done through the use of `Expected<T, E>`.

This works close to `std::expected` (Which I do not use, because it is C++23) and Rust `Result<T, E>`.

A function `SomeClass foobar()` that would normally `throw` should instead be written as:

`Expected<SomeClass, Error> foobar()`

and return an `Expected`.

The `Expected` can be inspected with `ok()` to check whether the result of the function is ok or an error has occurred.
With `Expected<SomeClass, Error>.unpack_ok()` one can get the `SomeClass` result out of the `Expected`. With `Expected<Someclass, Error>.unpack_error()` one can get the Error value.
`unpack_ok` and `unpack_error` _will_ throw an exception if you try to unpack the error out of Expected that contains a result value and if you try to unpack the ok value if the Expected contains an error value.
So always check that `ok()` before `unpack_ok()` and `!ok()` for `unpack_error()`.

## `clang-tidy`

`clang-tidy` is a modern linter and seanerbus-cpp ships with a strict `.clang-tidy` config for checking for C++ mistakes.

Due to the insane flakiness of its results, `clang-tidy` is not enabled in the CI. However looking at its hints and implemented the sane ones is advised from time to time.

The following `run-clang-tidy` invocation results in an acceptable amount of false positives:

```bash
run-clang-tidy -use-color 1   -exclude-header-filter '.*lib/fmt.*' -source-filter '.*seanerbus-cpp/src.*'
```
