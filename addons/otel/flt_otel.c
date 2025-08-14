#include <ctype.h>
#include <stdint.h>

#include <haproxy/api.h>
#include <haproxy/channel-t.h>
#include <haproxy/cli.h>
#include <haproxy/errors.h>
#include <haproxy/filters.h>
#include <haproxy/http_ana.h>
#include <haproxy/http_htx.h>
#include <haproxy/htx.h>
#include <haproxy/log.h>
#include <haproxy/proxy-t.h>
#include <haproxy/sample.h>
#include <haproxy/stream.h>
#include <haproxy/time.h>
#include <haproxy/tools.h>

#include "opentelemetry.h"

const char *otel_flt_id = "OpenTelemetry filter";

#if !defined(PFX)
#define PFX "[INSTANA] "
#endif

/* Filter operations */
struct flt_ops otel_ops;


/* OpenTelemetry filter configuration */
struct otel_config {
    struct proxy *proxy;    /* Proxy this filter is attached to */
    char *name;             /* Filter name */
    char *endpoint;         /* OpenTelemetry collector endpoint */
};

/* OpenTelemetry filter instance state */
struct otel_state {
    struct otel_config *config;  /* Filter configuration */
    unsigned int flags;          /* OTEL_SF_* flags */
    /* Add more state variables as needed */
};

/***************************************************************************
 * Hooks that manage the filter lifecycle (init/check/deinit)
 **************************************************************************/

/* Initialize the filter. Returns -1 on error, else 0. */
static int otel_init(struct proxy *px, struct flt_conf *fconf)
{
    struct otel_config *conf = fconf->conf;

    if (conf->name)
        memprintf(&conf->name, "%s/%s", conf->name, px->id);
    else
        memprintf(&conf->name, "OTEL/%s", px->id);

    fconf->flags |= FLT_CFG_FL_HTX;
    fconf->conf = conf;
    
    void* otel_create_tracer_provider(const char* service_name,
                                      const char* service_version,
                                      const char* endpoint);

    ha_notice("OpenTelemetry filter '%s' initialized\n", conf->name);
    return 0;
}

/* Free resources allocated by the OpenTelemetry filter. */
static void otel_deinit(struct proxy *px, struct flt_conf *fconf) {
    struct otel_config *conf = fconf->conf;

    if (conf) {
        ha_notice("OpenTelemetry filter '%s' deinitialized\n", conf->name);
        free(conf->name);
        free(conf->endpoint);
        free(conf);
    }
    fconf->conf = NULL;
}

/* Check configuration of the OpenTelemetry filter for a specified proxy.
 * Return 1 on error, else 0. */
static int
otel_check(struct proxy *px, struct flt_conf *fconf)
{
    struct otel_config *conf = fconf->conf;

    if (px->mode != PR_MODE_HTTP) {
        ha_alert("'%s' : OpenTelemetry filter can only be used in HTTP mode.\n", px->id);
        return 1;
    }

    if (!conf->endpoint) {
        ha_alert("'%s' : OpenTelemetry filter requires an endpoint.\n", px->id);
        return 1;
    }

    return 0;
}

/**************************************************************************
 * Hooks to handle start/stop of streams
 *************************************************************************/

/* Called when a filter instance is created and attach to a stream */
static int
otel_attach(struct stream *s, struct filter *filter)
{
    struct otel_config *conf = FLT_CONF(filter);
    struct otel_state *state;

    state = calloc(1, sizeof(*state));
    if (!state)
        return 0;

    state->config = conf;
    filter->ctx = state;

    /* Filter attached */
    return 1;
}

/* Called when a filter instance is detach from a stream, just before its
 * destruction */
static void
otel_detach(struct stream *s, struct filter *filter)
{
    struct otel_state *state = filter->ctx;

    if (state) {
        /* Clean up any state resources */
        free(state);
        filter->ctx = NULL;
    }
}

/* Called when a stream is created */
static int
otel_stream_start(struct stream *s, struct filter *filter)
{
    struct otel_state *state = filter->ctx;

    if (!state)
        return 1;

    /* Register for HTTP message analysis */
    filter->pre_analyzers |= (AN_REQ_HTTP_PROCESS_FE | AN_RES_HTTP_PROCESS_BE);

    return 1;
}

/* Called when a backend is set for a stream */
static int
otel_stream_set_backend(struct stream *s, struct filter *filter,
                       struct proxy *be)
{
    struct otel_state *state = filter->ctx;

    if (!state)
        return 1;

    /* Handle backend selection if needed */
    return 1;
}

/* Called when a stream is destroyed */
static void
otel_stream_stop(struct stream *s, struct filter *filter)
{
    struct otel_state *state = filter->ctx;

    if (!state)
        return;

    /* Clean up any stream-specific resources */
}

/**************************************************************************
 * Hooks to filter HTTP messages
 *************************************************************************/

/* Called when we receive HTTP headers */
static int
otel_http_headers(struct stream *s, struct filter *filter,
                 struct http_msg *msg)
{
    struct otel_state *state = filter->ctx;
    struct otel_config *conf = state->config;
    struct htx *htx = htxbuf(&msg->chn->buf);

    /* Process HTTP headers for tracing */
    if (!(msg->chn->flags)) {
        /* Request headers */
        ha_diag_warning("OpenTelemetry: Processing request headers for %s\n", conf->name);
    } else {
        /* Response headers */
        ha_diag_warning("OpenTelemetry: Processing response headers for %s\n", conf->name);
    }

    return 1;
}

/* Called when we receive HTTP data */
static int
otel_http_payload(struct stream *s, struct filter *filter, struct http_msg *msg,
                 unsigned int offset, unsigned int len)
{
    struct otel_state *state = filter->ctx;

    if (!state)
        return len;

    /* Process HTTP payload data if needed */
    return len;
}

/* Called when the HTTP message is completely processed */
static int
otel_http_end(struct stream *s, struct filter *filter, struct http_msg *msg)
{
    struct otel_state *state = filter->ctx;

    if (!state)
        return 1;

    /* Process end of HTTP message */
    return 1;
}

/********************************************************************
 * Functions that manage the filter initialization
 ********************************************************************/
struct flt_ops otel_ops = {
    /* Manage OpenTelemetry filter, called for each filter declaration */
    .init              = otel_init,
    .deinit            = otel_deinit,
    .check             = otel_check,

    /* Handle start/stop of streams */
    .attach            = otel_attach,
    .detach            = otel_detach,
    .stream_start      = otel_stream_start,
    .stream_set_backend = otel_stream_set_backend,
    .stream_stop       = otel_stream_stop,

    /* Filter HTTP messages */
    .http_headers      = otel_http_headers,
    .http_payload      = otel_http_payload,
    .http_end          = otel_http_end,
};

/* Return -1 on error, else 0 */
static int
parse_otel_flt(char **args, int *cur_arg, struct proxy *px,
              struct flt_conf *fconf, char **err, void *private)
{
    struct otel_config *conf;
    int pos = *cur_arg;

    conf = calloc(1, sizeof(*conf));
    if (!conf) {
        memprintf(err, "%s: out of memory", args[*cur_arg]);
        return -1;
    }
    conf->proxy = px;

    if (strcmp(args[pos], "otel") == 0) {
        pos++;

        while (*args[pos]) {
            if (strcmp(args[pos], "name") == 0) {
                if (!*args[pos + 1]) {
                    memprintf(err, "'%s' : '%s' option without value",
                              args[*cur_arg], args[pos]);
                    goto error;
                }
                if (conf->name) {
                    memprintf(err, "'%s' : '%s' option already defined",
                              args[*cur_arg], args[pos]);
                    goto error;
                }
                conf->name = strdup(args[pos + 1]);
                if (!conf->name) {
                    memprintf(err, "%s: out of memory", args[*cur_arg]);
                    goto error;
                }
                pos += 2;
            }
            else if (strcmp(args[pos], "endpoint") == 0) {
                if (!*args[pos + 1]) {
                    memprintf(err, "'%s' : '%s' option without value",
                              args[*cur_arg], args[pos]);
                    goto error;
                }
                if (conf->endpoint) {
                    memprintf(err, "'%s' : '%s' option already defined",
                              args[*cur_arg], args[pos]);
                    goto error;
                }
                conf->endpoint = strdup(args[pos + 1]);
                if (!conf->endpoint) {
                    memprintf(err, "%s: out of memory", args[*cur_arg]);
                    goto error;
                }
                pos += 2;
            }
            else
                break;
        }
        *cur_arg = pos;
        fconf->id   = otel_flt_id;
        fconf->ops  = &otel_ops;
        fconf->conf = conf;
        return 0;
    }

error:
    if (conf->name)
        free(conf->name);
    if (conf->endpoint)
        free(conf->endpoint);
    free(conf);
    return -1;
}

/* Declare the filter parser for "otel" keyword */
static struct flt_kw_list flt_kws = { "OTEL", { }, {
        { "otel", parse_otel_flt, NULL },
        { NULL, NULL, NULL },
    }
};

INITCALL1(STG_REGISTER, flt_register_keywords, &flt_kws);
