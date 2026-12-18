//
// record.h - header file for the record layer
//
#ifndef RECORD_H
#define RECORD_H

#include "csvclean.h"   // needs csvc_field
#include <stdbool.h>
#include <stddef.h>


// To keep track of the fields data while building up
// the record.
//
typedef struct rec_item {
    size_t  offset;
    size_t  len;
    bool    quoted;
} rec_item;

// rec_ainfo  info about the growing arrays
//
typedef struct rec_ainfo {
    size_t      cap;                // elements that fit
    size_t      used;               // elements filled;
                                    //  for fields_sz: the number
                                    //  of fields.
} rec_ainfo;


// The rec(ord) definition
//
typedef struct rec {
    char *          bytes;          // the data of the fields
    rec_item *      items;          // bookkeeping for bytes
    csvc_field *    fields;         // The collection of fields
    rec_ainfo       bytes_sz;       // stats on the byte array
    rec_ainfo       fields_sz;      // stats on items and fields
} rec;

// ========== Function Headers ======================================= //

// csvc_status rec_init(rec *r)
//
//      Initializes rec. Set values to 0 and pointers to NULL
//
//  Return values:
//      CSVC_OK               Ok
//      CSVC_ERR_INVALID      bad argument
//
CSVC_NODISCARD csvc_status rec_init(rec *r);

// csvc_status rec_add_field(rec *r, const csvc_field *f)
//
//      Add a field to this record. If needed it will re-allocate memory
//      for bytes, items and fields.
//
//  Return values:
//      CSVC_OK               Ok
//      CSVC_ERR_INVALID      bad argument
//      CSVC_ERR_NOMEM        cannot allocate memory
//
CSVC_NODISCARD csvc_status rec_add_field(rec *r, const csvc_field *f);

// csvc_status rec_get_fields(rec *r, size_t *n, const csvc_field **f)
//
//      Build the internal fields array and return number of
//      fields *n and a pointer to the array *f to the caller.
//
//  Return values:
//      CSVC_OK               Ok
//      CSVC_ERR_INVALID      bad argument
//
//  If there are currently no fields in the record, rec_get_fields will
//  return  *n = 0 and *f will be  NULL. On failure will also return
//  *n = 0 and *f = NULL.
//
CSVC_NODISCARD csvc_status rec_get_fields(rec *r, size_t *n, const csvc_field **f);


// void rec_clear(rec *r)
//
//      Resets record data. but keeps memory allocation for future
//      records to be processed.  Only rec_free() clears the memory
//      allocations.
//
void rec_clear(rec *r);


// void rec_free(rec *r)
//
//      Last call, clean-up. It frees bytes, items and fields.
//      and sets values to 0 and pointers to NULL.  Therefore it
//      is safe to call rec_free() twice. If the given r == NULL
//      nothing will happen.
//
void rec_free(rec *r);

#endif // RECORD_H
