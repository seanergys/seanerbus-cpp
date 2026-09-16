# Examples of using the SeanerBUS client libraries

This directory contains basic examples for using the SeanerBUS C and C++ client libraries.

## c_address_example

This C example creates an address, reads its two UUID parts, and releases it.

```
$ ./c_address_example
address upper=1, lower=2
```

## c_subscribe_example

This C example connects to DemoBUS, subscribes to the UUID supplied on the command line, and
prints the type and byte size of each received generic message. It demonstrates C API connection
and address ownership, callback error reporting, and the `poll`/`get_fd`/`handle` event loop.

```
$ ./c_subscribe_example 7bc3d210-a49f-4422-8fe8-26ca480d0e1f
received payload type=1, size=...
```

## subscribe_test

This example will subscribe to the UUID given on the command line, expecting TimeValueV1 values:

```
$ ./subscribe_test 7bc3d210-a49f-4422-8fe8-26ca480d0e1f


time=1, value=1
time=2, value=2
time=3, value=3
[...]
```

## publish_test 

This example publishes TimeValueV1 messages on the address given on the command line.

```
./publish_test 7bc3d210-a49f-4422-8fe8-26ca480d0e1f

Publishing time=0, value=0
Publishing time=1, value=1
Publishing time=2, value=2
```

## request_test

This sends a HelloWorldReqV1 to the address specified on the command line, printing the resulting HelloWorldResV1

```
$ ./request_test 7bc3d210-a49f-4422-8fe8-26ca480d0e1f
Got answer to request: Appreciate your "Hello World"
```

## response_test

This registers the Address given on the command line as an endpoint for request/response. On an incoming HelloWorldReqV1 it answers with a HelloWorldResV1.

```
$ ./response_test 7bc3d210-a49f-4422-8fe8-26ca480d0e1f
Got incoming HelloWorldReqV1: Hello World
```
