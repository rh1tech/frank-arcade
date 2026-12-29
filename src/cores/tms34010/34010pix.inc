// license:BSD-3-Clause
// copyright-holders:Alex Pasadyn,Zsolt Vasvari
/* the TMS34010's pixel reads, writes and raster operations (from MAME) */

#define RP(m1,m2)                                           \
	return (pixel_read_word(offset & 0xfffffff0) >> (offset & m1)) & m2;

static uint32_t read_pixel_1(uint32_t offset) { RP(0x0f,0x01) }
static uint32_t read_pixel_2(uint32_t offset) { RP(0x0e,0x03) }
static uint32_t read_pixel_4(uint32_t offset) { RP(0x0c,0x0f) }
static uint32_t read_pixel_8(uint32_t offset) { RP(0x08,0xff) }
static uint32_t read_pixel_16(uint32_t offset)
{
	return pixel_read_word(offset & 0xfffffff0);
}
static uint32_t read_pixel_32(uint32_t offset)
{
	/* TODO: Plane masking */
	return TMS34010_RDMEM_DWORD(offset & 0xffffffe0);
}

/* No Raster Op + No Transparency */
#define WP(m1,m2)                                                                           \
	uint32_t a = offset & 0xfffffff0;                                                       \
	const uint32_t original = TMS34010_RDMEM_WORD(a);                                       \
	uint32_t pix = original;                                                                \
	uint32_t shiftcount = offset & m1;                                                      \
 \
	data &= m2;                                                                             \
	pix = (pix & ~(m2 << shiftcount)) | (data << shiftcount);                               \
	pixel_write_word(a, pix, original);

/* No Raster Op + Transparency */
#define WP_T(m1,m2)                                                                         \
	data &= m2;                                                                             \
	if (data)                                                                               \
	{                                                                                       \
		uint32_t a = offset & 0xfffffff0;                                                   \
		const uint32_t original = TMS34010_RDMEM_WORD(a);                                   \
		uint32_t pix = original;                                                            \
		uint32_t shiftcount = offset & m1;                                                  \
 \
		pix = (pix & ~(m2 << shiftcount)) | (data << shiftcount);                           \
		pixel_write_word(a, pix, original);                                                 \
	}

/* Raster Op + No Transparency */
#define WP_R(m1,m2)                                                                         \
	uint32_t a = offset & 0xfffffff0;                                                       \
	const uint32_t original = TMS34010_RDMEM_WORD(a);                                       \
	uint32_t pix = original & ~plane_mask();                                                \
	uint32_t shiftcount = offset & m1;                                                      \
 \
	data = T.raster_op(data & m2, (pix >> shiftcount) & m2) & m2;                  \
	pix = (pix & ~(m2 << shiftcount)) | (data << shiftcount);                               \
	pixel_write_word(a, pix, original);

/* Raster Op + Transparency */
#define WP_R_T(m1,m2)                                                                       \
	uint32_t a = offset & 0xfffffff0;                                                       \
	const uint32_t original = TMS34010_RDMEM_WORD(a);                                       \
	uint32_t pix = original & ~plane_mask();                                                \
	uint32_t shiftcount = offset & m1;                                                      \
 \
	data = T.raster_op(data & m2, (pix >> shiftcount) & m2) & m2;                  \
	if (data)                                                                               \
	{                                                                                       \
		pix = (pix & ~(m2 << shiftcount)) | (data << shiftcount);                           \
		pixel_write_word(a, pix, original);                                                 \
	}

/* No Raster Op + No Transparency */
static void write_pixel_1(uint32_t offset, uint32_t data) { WP(0x0f, 0x01); }
static void write_pixel_2(uint32_t offset, uint32_t data) { WP(0x0e, 0x03); }
static void write_pixel_4(uint32_t offset, uint32_t data) { WP(0x0c, 0x0f); }
static void write_pixel_8(uint32_t offset, uint32_t data) { WP(0x08, 0xff); }
static void write_pixel_16(uint32_t offset, uint32_t data)
{
	pixel_write_word(offset & 0xfffffff0, data);
}
static void write_pixel_32(uint32_t offset, uint32_t data)
{
	/* TODO: plane masking */
	TMS34010_WRMEM_DWORD(offset & 0xffffffe0, data);
}

/* No Raster Op + Transparency */
static void write_pixel_t_1(uint32_t offset, uint32_t data) { WP_T(0x0f, 0x01); }
static void write_pixel_t_2(uint32_t offset, uint32_t data) { WP_T(0x0e, 0x03); }
static void write_pixel_t_4(uint32_t offset, uint32_t data) { WP_T(0x0c, 0x0f); }
static void write_pixel_t_8(uint32_t offset, uint32_t data) { WP_T(0x08, 0xff); }
static void write_pixel_t_16(uint32_t offset, uint32_t data)
{
	if (data)
		pixel_write_word(offset & 0xfffffff0, data);
}
static void write_pixel_t_32(uint32_t offset, uint32_t data)
{
	/* TODO: plane masking */
	if (data)
		TMS34010_WRMEM_DWORD(offset & 0xffffffe0, data);
}

/* Raster Op + No Transparency */
static void write_pixel_r_1(uint32_t offset, uint32_t data) { WP_R(0x0f, 0x01); }
static void write_pixel_r_2(uint32_t offset, uint32_t data) { WP_R(0x0e, 0x03); }
static void write_pixel_r_4(uint32_t offset, uint32_t data) { WP_R(0x0c, 0x0f); }
static void write_pixel_r_8(uint32_t offset, uint32_t data) { WP_R(0x08, 0xff); }
static void write_pixel_r_16(uint32_t offset, uint32_t data)
{
	uint32_t a = offset & 0xfffffff0;
	const uint32_t original = TMS34010_RDMEM_WORD(a);
	data = T.raster_op(data, original & ~plane_mask());
	pixel_write_word(a, data, original);
}
static void write_pixel_r_32(uint32_t offset, uint32_t data)
{
	/* TODO: plane masking */
	uint32_t a = offset & 0xffffffe0;
	TMS34010_WRMEM_DWORD(a, T.raster_op(data, TMS34010_RDMEM_DWORD(a)));
}

/* Raster Op + Transparency */
static void write_pixel_r_t_1(uint32_t offset, uint32_t data) { WP_R_T(0x0f,0x01); }
static void write_pixel_r_t_2(uint32_t offset, uint32_t data) { WP_R_T(0x0e,0x03); }
static void write_pixel_r_t_4(uint32_t offset, uint32_t data) { WP_R_T(0x0c,0x0f); }
static void write_pixel_r_t_8(uint32_t offset, uint32_t data) { WP_R_T(0x08,0xff); }
static void write_pixel_r_t_16(uint32_t offset, uint32_t data)
{
	uint32_t a = offset & 0xfffffff0;
	const uint32_t original = TMS34010_RDMEM_WORD(a);
	data = T.raster_op(data, original & ~plane_mask());

	if (data)
		pixel_write_word(a, data, original);
}
static void write_pixel_r_t_32(uint32_t offset, uint32_t data)
{
	/* TODO: plane masking */
	uint32_t a = offset & 0xffffffe0;
	data = T.raster_op(data, TMS34010_RDMEM_DWORD(a));

	if (data)
		TMS34010_WRMEM_DWORD(a, data);
}

/* Raster operations */
static uint32_t raster_op_1(uint32_t newpix, uint32_t oldpix)  { return newpix & oldpix; }
static uint32_t raster_op_2(uint32_t newpix, uint32_t oldpix)  { return newpix & ~oldpix; }
static uint32_t raster_op_3(uint32_t newpix, uint32_t oldpix)  { return 0; }
static uint32_t raster_op_4(uint32_t newpix, uint32_t oldpix)  { return newpix | ~oldpix; }
static uint32_t raster_op_5(uint32_t newpix, uint32_t oldpix)  { return ~(newpix ^ oldpix); }
static uint32_t raster_op_6(uint32_t newpix, uint32_t oldpix)  { return ~oldpix; }
static uint32_t raster_op_7(uint32_t newpix, uint32_t oldpix)  { return ~(newpix | oldpix); }
static uint32_t raster_op_8(uint32_t newpix, uint32_t oldpix)  { return newpix | oldpix; }
static uint32_t raster_op_9(uint32_t newpix, uint32_t oldpix)  { return oldpix; }
static uint32_t raster_op_10(uint32_t newpix, uint32_t oldpix) { return newpix ^ oldpix; }
static uint32_t raster_op_11(uint32_t newpix, uint32_t oldpix) { return ~newpix & oldpix; }
static uint32_t raster_op_12(uint32_t newpix, uint32_t oldpix) { return 0xffff; }
static uint32_t raster_op_13(uint32_t newpix, uint32_t oldpix) { return ~newpix | oldpix; }
static uint32_t raster_op_14(uint32_t newpix, uint32_t oldpix) { return ~(newpix & oldpix); }
static uint32_t raster_op_15(uint32_t newpix, uint32_t oldpix) { return ~newpix; }
static uint32_t raster_op_16(uint32_t newpix, uint32_t oldpix) { return newpix + oldpix; }
static uint32_t raster_op_17(uint32_t newpix, uint32_t oldpix)
{
	uint32_t max = (uint32_t)0xffffffff >> (32 - IOREG(REG_PSIZE));
	uint32_t res = newpix + oldpix;
	return (res > max) ? max : res;
}
static uint32_t raster_op_18(uint32_t newpix, uint32_t oldpix) { return oldpix - newpix; }
static uint32_t raster_op_19(uint32_t newpix, uint32_t oldpix) { return (oldpix > newpix) ? oldpix - newpix : 0; }
static uint32_t raster_op_20(uint32_t newpix, uint32_t oldpix) { return (oldpix > newpix) ? oldpix : newpix; }
static uint32_t raster_op_21(uint32_t newpix, uint32_t oldpix) { return (oldpix > newpix) ? newpix : oldpix; }



