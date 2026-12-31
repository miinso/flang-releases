#include <ISO_Fortran_binding.h>
int extent(CFI_cdesc_t *a) {
  if (a->version != CFI_VERSION || a->type != CFI_type_float || a->rank != 1) return -1;
  return (int)a->dim[0].extent;
}
