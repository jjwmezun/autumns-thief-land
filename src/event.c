#include "event.h"

static unsigned int failure = 0;

unsigned int event_get_failure()
{
    return failure;
}

void event_reset()
{
    failure = 0;
}

void event_set_failure()
{
    failure = 1;
}
