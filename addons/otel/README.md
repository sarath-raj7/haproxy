# OpenTelemetry Filter for HAProxy

This filter adds OpenTelemetry tracing capabilities to HAProxy, allowing you to monitor and trace HTTP requests as they flow through your HAProxy instances.

## Overview

The OpenTelemetry filter captures HTTP request and response data and sends it to an OpenTelemetry collector for processing. This enables distributed tracing across your entire infrastructure.

## Features

- HTTP request and response tracing
- Integration with OpenTelemetry collectors

## Building HAProxy with OpenTelemetry Support

To build HAProxy with OpenTelemetry support, use:

```
make TARGET=linux-glibc USE_OPENTELEMETRY=1
```

## Example Configuration

See the `haproxy.cfg` file in this directory for a complete example configuration.