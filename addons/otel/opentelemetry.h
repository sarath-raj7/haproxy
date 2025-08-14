/*
 * OpenTelemetry C Wrapper API
 *
 * This header defines the interface between the HAProxy OpenTelemetry filter
 * and the OpenTelemetry C++ library through a C wrapper.
 */

#ifndef OPENTELEMETRY_H
#define OPENTELEMETRY_H

/*
 * Create a tracer provider with the specified service information and collector endpoint.
 * Returns a handle to the tracer provider or NULL on failure.
 */
void* otel_create_tracer_provider(const char* service_name,
                                 const char* service_version,
                                 const char* endpoint);

/*
 * Destroy a tracer provider and free associated resources.
 */
void otel_destroy_tracer_provider(void* provider);

/*
 * Create a new span with the given name.
 * Returns a handle to the span or NULL on failure.
 */
void* otel_create_span(void* provider, const char* name);

/*
 * End a span and record its completion.
 */
void otel_end_span(void* span);

/*
 * Record an event with the given name on a span.
 */
void otel_span_add_event(void* span, const char* name);

/*
 * Record an error event on a span.
 */
void otel_span_record_error(void* span, const char* message);

/*
 * Set the status of a span.
 * status_code: 0 = Unset, 1 = Ok, 2 = Error
 */
void otel_span_set_status(void* span, int status_code, const char* description);


#endif // OPENTELEMETRY_H
