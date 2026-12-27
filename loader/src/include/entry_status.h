#ifndef ENTRY_STATUS_H
#define ENTRY_STATUS_H

/* INFO: Value the injector's entry() returns to the tracer in the return register.
           A fixed tag in the upper bytes makes a garbage register value (for
           example from an entry() that crashed back to the return address)
           impossible to mistake for success. */
#define ENTRY_STATUS_TAG          0x525A0000u /* 'RZ' */
#define ENTRY_STATUS_OK           (ENTRY_STATUS_TAG | 0x4F4Bu) /* 'OK' */
#define ENTRY_STATUS_STAT_FAILED  (ENTRY_STATUS_TAG | 0x0001u)
#define ENTRY_STATUS_NO_DAEMON    (ENTRY_STATUS_TAG | 0x0002u)

#endif /* ENTRY_STATUS_H */
