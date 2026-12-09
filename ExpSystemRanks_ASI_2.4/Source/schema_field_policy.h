/* Overflow-safe bounds check for reflected field metadata. */
static int schema_field_valid(unsigned size,unsigned off,unsigned elem,unsigned dim){
 return size&&size<=0x100000&&off<size&&elem&&dim&&elem<=(size-off)/dim;
}
