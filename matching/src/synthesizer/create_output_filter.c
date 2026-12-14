#include "common.h"
#include "sdk/filters.h"

void create_output_filter(OutputFilter *output)
{
    initialize_signal_filter(&output->base, emit_output_commands, set_filter_parameter, 3);
    output->destination = NULL;
    output->first = 1;
}
