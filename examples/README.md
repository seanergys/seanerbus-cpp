# Examples of using the SeanerBUS client libraries

This directory contains basic examples for using the SeanerBUS C and C++ client libraries.

## c_address_example

This C example creates an address, reads its two UUID parts, and releases it.

```
$ ./c_address_example
address upper=1, lower=2
```

## c_subscribe_example

This C example connects to SeanerBroker, subscribes to the UUID supplied on the command line, and
decodes received messages as `TimeValueV1` payloads. It prints the time and value, followed by
the payload type and byte size. It demonstrates C API connection and entity ownership,
callback error reporting, typed reader destruction, and the `poll`/`get_fd`/`handle` event loop.
The reader owns a copy of the decoded payload, while the callback's message is borrowed.

SeanerBroker must be available at `seanerbroker://localhost:5398`. Use the same UUID as the publisher.

```
$ ./c_subscribe_example 7bc3d210-a49f-4422-8fe8-26ca480d0e1f
Received: 0 0.000000
received payload type=0, size=...
```

## c_publish_example

This C example connects to SeanerBroker at `seanerbroker://localhost:5398` and publishes
`TimeValueV1` messages to the UUID supplied on the command line.
It creates a typed builder, sets `Time` and `Value`, and converts the payload into a message.
The time and value start at zero and increase by one after each message.
The publish callback waits one second before submitting the next message.
The example runs until an error or external termination and prints only errors.

```
$ ./c_publish_example 7bc3d210-a49f-4422-8fe8-26ca480d0e1f
```

The conversion creates an independent owned message and does not consume the builder.
Both require explicit destruction. The current publisher example omits that cleanup
for each message and builder.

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
