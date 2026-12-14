// SPDX-License-Identifier: GPL-2.0-only
/*
 * VC-1 request decoding with the Amlogic VC-1 firmware loaded by the
 * secure world (S4 and later).
 *
 * On S4 and later SoCs the AMRISC instruction memory can only be written
 * by the secure monitor, which loads the Amlogic microcode from the
 * video_ucode.bin package. The VC-1 microcode is a stream decoder: it
 * parses the sequence, entry-point and picture headers itself and asks the
 * host for the destination and reference buffers of each picture.
 *
 * The microcode runs for the whole session on a stream ring. Every request
 * appends its picture, preceded by a sequence and an entry-point header
 * synthesized from the controls whenever these change. When the picture
 * header is parsed the microcode stops with PIC_HEADER_DONE and the host
 * names the destination (CANVAS_BUF_REG) and the references (ANC0/ANC1)
 * of the request. The microcode reports a picture in VC1_BUFFEROUT only
 * together with the header of the next one, but it stops with PARAM_CHECK
 * at every start code it reaches: a start code which closes the picture
 * therefore marks the end of its decoding.
 *
 * The protocol follows the Amlogic vvc1 driver with NEW_DRV_VER 3.
 *
 * The Simple and Main profiles have no start codes in the bitstream. For
 * them the microcode runs in its WMV3 mode, in which it takes the stream
 * framing of the Amlogic player: a sequence header chunk carrying the
 * picture size and STRUCT_C, and in front of every picture a chunk with
 * the size of the picture data. The fields of these chunks are separated
 * by 0x88 marker bytes so that they cannot form a start code. In this mode
 * the microcode reads through other start codes and stops with PARAM_CHECK
 * only at a chunk, so a picture is closed by an empty frame chunk. The
 * Complex profile is not supported.
 */

#include <linux/delay.h>
#include <linux/unaligned.h>
#include <linux/workqueue.h>
#include <media/v4l2-mem2mem.h>
#include <media/videobuf2-dma-contig.h>

#include "codec_vc1.h"
#include "dos_regs.h"
#include "amvdec_helpers.h"
#include "amvdec_tee.h"

/* Firmware interface registers */
#define VC1_PIC_RATIO		AV_SCRATCH_0
#define VC1_FORMAT		AV_SCRATCH_4
#define ANC1_CANVAS_REG		AV_SCRATCH_5
#define VC1_ERROR_COUNT		AV_SCRATCH_6
#define VC1_SOS_COUNT		AV_SCRATCH_7
#define VC1_BUFFERIN		AV_SCRATCH_8
#define VC1_BUFFEROUT		AV_SCRATCH_9
#define VC1_REPEAT_COUNT	AV_SCRATCH_A
#define VC1_OFFSET_REG		AV_SCRATCH_C
#define CANVAS_BUF_REG		AV_SCRATCH_D
#define ANC0_CANVAS_REG		AV_SCRATCH_E
#define MEM_OFFSET_REG		AV_SCRATCH_F
#define DECODE_STATUS		AV_SCRATCH_H
#define VC1_PIC_INFO		AV_SCRATCH_J
#define VC1_PIC_TYPE		AV_SCRATCH_K
#define VC1_DEBUG_FLAG		AV_SCRATCH_L
#define DEBUG_REG1		AV_SCRATCH_M
#define DEBUG_REG2		AV_SCRATCH_N

#define DECODE_STATUS_SEQ_HEADER_DONE	1
#define DECODE_STATUS_PIC_HEADER_DONE	2
#define DECODE_STATUS_PIC_SKIPPED	3
#define DECODE_STATUS_BUF_INVALID	4
#define DECODE_STATUS_PARAM_CHECK	5

/* VC1_BUFFEROUT: buffer index + 1, picture type, interlace, BI */
#define BUFFEROUT_INDEX(r)	((((r) & 7) - 1) & 3)
#define BUFFEROUT_TYPE(r)	(((r) >> 3) & 7)
#define BUFFEROUT_BI		BIT(8)

/* Written to VC1_BUFFEROUT before the start: host protocol version */
#define VC1_TEE_DRV_VER		3
/* VC1_FORMAT */
#define VC1_TEE_FORMAT_WMV3	0
#define VC1_TEE_FORMAT_WVC1	1

#define VC1_TEE_SLOTS		4
#define VC1_TEE_NONE		0xffffffff
#define VC1_TEE_WORKSPACE_SIZE	SZ_2M
/* The firmware addresses its workspace relative to this address */
#define VC1_TEE_WORKSPACE_BASE	0x01f00000
#define VC1_TEE_RING_SIZE	SZ_2M
#define VC1_TEE_RING_ALIGN	8
/*
 * Zeros after each picture. The VIFIFO DMA fetches whole blocks and the
 * VLD keeps a few hundred bytes buffered ahead of the parser: without
 * enough data behind it the end of a picture never reaches the parser.
 */
#define VC1_TEE_PADDING		SZ_4K
#define VC1_TEE_HEADERS_MAX	64
#define VC1_TEE_TIMEOUT_MS	1000

#define VC1_SC_SEQUENCE		0x0f
#define VC1_SC_ENTRYPOINT	0x0e
#define VC1_SC_FRAME		0x0d
#define VC1_SC_FIELD		0x0c
#define VC1_SC_FRAME_USER	0x1d
/* Chunk types of the WMV3 stream framing */
#define VC1_WMV3_SEQUENCE	0x10
#define VC1_WMV3_FRAME		0x0d
#define VC1_WMV3_CHUNK_SIZE	22
#define VC1_WMV3_STRUCT_C_SIZE	4
#define VC1_WMV3_SEQUENCE_SIZE	(VC1_WMV3_CHUNK_SIZE + 4 + \
				 VC1_WMV3_STRUCT_C_SIZE)

/*
 * The microcode stops with PARAM_CHECK at the start code which follows a
 * picture, after it has decoded the picture. Every picture is therefore
 * closed with the start code of frame-level user data, which the microcode
 * then skips like any user data.
 */
static u8 vc1_tee_end_sc = VC1_SC_FRAME_USER;

struct codec_vc1_tee {
	struct amvdec_session *sess;

	void *ws_vaddr;
	dma_addr_t ws_paddr;
	void *ring_vaddr;
	dma_addr_t ring_paddr;
	u32 wp;
	/* Ring offset just past the end of the picture being decoded */
	u32 end;

	bool running;
	bool reload;
	/* The microcode runs in its WMV3 mode (Simple and Main profiles) */
	bool wmv3;
	bool headers_valid;
	struct v4l2_ctrl_vc1_sequence seq;
	struct v4l2_ctrl_vc1_entrypoint_header ep;

	/* Canvases of each CAPTURE buffer, allocated on first use */
	u32 canvas_spec[VB2_MAX_FRAME];

	/* CAPTURE buffer index held by each firmware buffer slot, or -1 */
	int slot_vb[VC1_TEE_SLOTS];
	/* Latest and previous anchors in decoding order, or -1 */
	int anchor_new;
	int anchor_old;

	/* The picture being decoded */
	struct vb2_v4l2_buffer *dst;
	u32 slot;
	u32 canvas_buf;
	u32 anc0;
	u32 anc1;
	bool decoding;
	bool anchor;
	bool first_field;
	bool second_field;
	unsigned int irqs;

	atomic_t busy;
	struct delayed_work timeout;
	struct work_struct field_done;
};

/* Bit writer with emulation prevention, for the synthesized headers */
struct vc1_tee_bits {
	u8 *buf;
	u32 len;
	u32 max;
	u32 acc;
	u32 nbits;
	u32 zeros;
};

static void vc1_tee_byte(struct vc1_tee_bits *b, u8 v)
{
	if (b->len >= b->max)
		return;
	/* 00 00 0x (x <= 3) becomes 00 00 03 0x */
	if (b->zeros >= 2 && v <= 3) {
		b->buf[b->len++] = 3;
		b->zeros = 0;
		if (b->len >= b->max)
			return;
	}
	b->buf[b->len++] = v;
	b->zeros = v ? 0 : b->zeros + 1;
}

static void vc1_tee_put(struct vc1_tee_bits *b, u32 v, u32 n)
{
	while (n--) {
		b->acc = (b->acc << 1) | ((v >> n) & 1);
		if (++b->nbits == 8) {
			vc1_tee_byte(b, b->acc);
			b->acc = 0;
			b->nbits = 0;
		}
	}
}

static void vc1_tee_start_code(struct vc1_tee_bits *b, u8 sc)
{
	static const u8 prefix[] = { 0, 0, 1 };
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(prefix) && b->len < b->max; i++)
		b->buf[b->len++] = prefix[i];
	if (b->len < b->max)
		b->buf[b->len++] = sc;
	b->zeros = 0;
}

/* Flushing bits: a one, then zeros up to the byte boundary */
static void vc1_tee_flush(struct vc1_tee_bits *b)
{
	vc1_tee_put(b, 1, 1);
	if (b->nbits)
		vc1_tee_put(b, 0, 8 - b->nbits);
}

/* SMPTE 421M 6.1: Advanced profile sequence header */
static void vc1_tee_sequence(struct vc1_tee_bits *b,
			     const struct v4l2_ctrl_vc1_sequence *seq)
{
	u32 f = seq->flags;

	vc1_tee_start_code(b, VC1_SC_SEQUENCE);
	vc1_tee_put(b, V4L2_VC1_PROFILE_ADVANCED, 2);
	vc1_tee_put(b, seq->level, 3);
	vc1_tee_put(b, seq->colordiff_format, 2);
	vc1_tee_put(b, seq->frmrtq_postproc, 3);
	vc1_tee_put(b, seq->bitrtq_postproc, 5);
	vc1_tee_put(b, !!(f & V4L2_VC1_SEQUENCE_FLAG_POSTPROCFLAG), 1);
	vc1_tee_put(b, seq->max_coded_width / 2 - 1, 12);
	vc1_tee_put(b, seq->max_coded_height / 2 - 1, 12);
	vc1_tee_put(b, !!(f & V4L2_VC1_SEQUENCE_FLAG_PULLDOWN), 1);
	vc1_tee_put(b, !!(f & V4L2_VC1_SEQUENCE_FLAG_INTERLACE), 1);
	vc1_tee_put(b, !!(f & V4L2_VC1_SEQUENCE_FLAG_TFCNTRFLAG), 1);
	vc1_tee_put(b, !!(f & V4L2_VC1_SEQUENCE_FLAG_FINTERPFLAG), 1);
	vc1_tee_put(b, 1, 1);		/* reserved */
	vc1_tee_put(b, !!(f & V4L2_VC1_SEQUENCE_FLAG_PSF), 1);
	vc1_tee_put(b, 0, 1);		/* DISPLAY_EXT */
	vc1_tee_put(b, 0, 1);		/* HRD_PARAM_FLAG */
	vc1_tee_flush(b);
}

/* SMPTE 421M 6.2: entry-point header */
static void vc1_tee_entrypoint(struct vc1_tee_bits *b,
			       const struct v4l2_ctrl_vc1_sequence *seq,
			       const struct v4l2_ctrl_vc1_entrypoint_header *ep)
{
	bool coded_size = ep->coded_width != seq->max_coded_width ||
			  ep->coded_height != seq->max_coded_height;
	u32 f = ep->flags;

	vc1_tee_start_code(b, VC1_SC_ENTRYPOINT);
	vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_BROKEN_LINK), 1);
	vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_CLOSED_ENTRY), 1);
	vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_PANSCAN), 1);
	vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_REFDIST), 1);
	vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_LOOPFILTER), 1);
	vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_FASTUVMC), 1);
	vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_EXTENDED_MV), 1);
	vc1_tee_put(b, ep->dquant, 2);
	vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_VSTRANSFORM), 1);
	vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_OVERLAP), 1);
	vc1_tee_put(b, ep->quantizer, 2);
	/* No HRD parameters in the sequence header, so no HRD_FULLNESS */
	vc1_tee_put(b, coded_size, 1);
	if (coded_size) {
		vc1_tee_put(b, ep->coded_width / 2 - 1, 12);
		vc1_tee_put(b, ep->coded_height / 2 - 1, 12);
	}
	if (f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_EXTENDED_MV)
		vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_EXTENDED_DMV), 1);
	vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_RANGE_MAPY), 1);
	if (f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_RANGE_MAPY)
		vc1_tee_put(b, ep->range_mapy, 3);
	vc1_tee_put(b, !!(f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_RANGE_MAPUV), 1);
	if (f & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_RANGE_MAPUV)
		vc1_tee_put(b, ep->range_mapuv, 3);
	vc1_tee_flush(b);
}

/*
 * A chunk of the WMV3 stream framing: start code, 24-bit length and a
 * 16-bit checksum of the length field, separated by 0x88 markers.
 */
static void vc1_wmv3_chunk(u8 *c, u8 type, u32 len)
{
	u32 i, sum = 0;

	c[0] = 0;
	c[1] = 0;
	c[2] = 1;
	c[3] = type;
	c[4] = 0;
	c[5] = (len >> 16) & 0xff;
	c[6] = 0x88;
	c[7] = (len >> 8) & 0xff;
	c[8] = len & 0xff;
	c[9] = 0x88;
	c[10] = 0xff;
	c[11] = 0xff;
	c[12] = 0x88;
	c[13] = 0xff;
	c[14] = 0xff;
	c[15] = 0x88;
	for (i = 4; i < 16; i++)
		sum += c[i];
	c[16] = (sum >> 8) & 0xff;
	c[17] = sum & 0xff;
	c[18] = 0x88;
	c[19] = (sum >> 8) & 0xff;
	c[20] = sum & 0xff;
	c[21] = 0x88;
}

/* SMPTE 421M Annex J.2: STRUCT_C of the Simple and Main profiles */
static u32 vc1_wmv3_struct_c(const struct v4l2_ctrl_vc1_sequence *seq,
			     const struct v4l2_ctrl_vc1_entrypoint_header *ep)
{
	u32 sf = seq->flags, ef = ep->flags, c = 0;

#define PUT(v, n)	(c = (c << (n)) | ((v) & GENMASK((n) - 1, 0)))
	PUT(seq->profile, 2);
	PUT(0, 1);			/* RES_Y411 */
	PUT(0, 1);			/* RES_SPRITE */
	PUT(seq->frmrtq_postproc, 3);
	PUT(seq->bitrtq_postproc, 5);
	PUT(!!(ef & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_LOOPFILTER), 1);
	PUT(0, 1);			/* RES_X8 */
	PUT(!!(sf & V4L2_VC1_SEQUENCE_FLAG_MULTIRES), 1);
	PUT(1, 1);			/* RES_FASTTX */
	PUT(!!(ef & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_FASTUVMC), 1);
	PUT(!!(ef & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_EXTENDED_MV), 1);
	PUT(ep->dquant, 2);
	PUT(!!(ef & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_VSTRANSFORM), 1);
	PUT(0, 1);			/* RES_TRANSTAB */
	PUT(!!(ef & V4L2_VC1_ENTRYPOINT_HEADER_FLAG_OVERLAP), 1);
	PUT(!!(sf & V4L2_VC1_SEQUENCE_FLAG_SYNCMARKER), 1);
	PUT(!!(sf & V4L2_VC1_SEQUENCE_FLAG_RANGERED), 1);
	PUT(seq->maxbframes, 3);
	PUT(ep->quantizer, 2);
	PUT(!!(sf & V4L2_VC1_SEQUENCE_FLAG_FINTERPFLAG), 1);
	PUT(!!(sf & V4L2_VC1_SEQUENCE_FLAG_RES_RTM), 1);
#undef PUT
	return c;
}

/*
 * The WMV3 sequence header chunk: the picture size, big endian, and
 * STRUCT_C as the codec private data of the stream.
 */
static u32 vc1_wmv3_sequence(u8 *buf,
			     const struct v4l2_ctrl_vc1_sequence *seq,
			     const struct v4l2_ctrl_vc1_entrypoint_header *ep)
{
	u32 c = vc1_wmv3_struct_c(seq, ep);
	u8 *p = buf + VC1_WMV3_CHUNK_SIZE;

	vc1_wmv3_chunk(buf, VC1_WMV3_SEQUENCE, VC1_WMV3_STRUCT_C_SIZE + 4);
	p[0] = (ep->coded_width >> 8) & 0xff;
	p[1] = ep->coded_width & 0xff;
	p[2] = (ep->coded_height >> 8) & 0xff;
	p[3] = ep->coded_height & 0xff;
	put_unaligned_be32(c, p + 4);
	return VC1_WMV3_SEQUENCE_SIZE;
}

static void codec_vc1_tee_timeout(struct work_struct *work);
static void codec_vc1_tee_field_done(struct work_struct *work);

static int codec_vc1_tee_start(struct amvdec_session *sess)
{
	struct amvdec_core *core = sess->core;
	struct codec_vc1_tee *m;
	unsigned int i;

	m = kzalloc_obj(*m);
	if (!m)
		return -ENOMEM;
	m->sess = sess;
	INIT_DELAYED_WORK(&m->timeout, codec_vc1_tee_timeout);
	INIT_WORK(&m->field_done, codec_vc1_tee_field_done);
	for (i = 0; i < VC1_TEE_SLOTS; i++)
		m->slot_vb[i] = -1;
	m->anchor_new = -1;
	m->anchor_old = -1;
	sess->priv = m;

	m->ws_vaddr = dma_alloc_coherent(core->dev, VC1_TEE_WORKSPACE_SIZE,
					 &m->ws_paddr, GFP_KERNEL);
	m->ring_vaddr = dma_alloc_coherent(core->dev, VC1_TEE_RING_SIZE,
					   &m->ring_paddr, GFP_KERNEL);
	if (!m->ws_vaddr || !m->ring_vaddr)
		return -ENOMEM;
	memset(m->ws_vaddr, 0, VC1_TEE_WORKSPACE_SIZE);
	memset(m->ring_vaddr, 0, VC1_TEE_RING_SIZE);
	return 0;
}

static int codec_vc1_tee_stop(struct amvdec_session *sess)
{
	struct codec_vc1_tee *m = sess->priv;
	struct amvdec_core *core = sess->core;

	if (!m)
		return 0;
	cancel_delayed_work_sync(&m->timeout);
	cancel_work_sync(&m->field_done);
	if (m->ws_vaddr)
		dma_free_coherent(core->dev, VC1_TEE_WORKSPACE_SIZE,
				  m->ws_vaddr, m->ws_paddr);
	if (m->ring_vaddr)
		dma_free_coherent(core->dev, VC1_TEE_RING_SIZE,
				  m->ring_vaddr, m->ring_paddr);
	kfree(m);
	sess->priv = NULL;
	return 0;
}

static void codec_vc1_tee_halt(struct amvdec_core *core)
{
	int i;

	meson_amvdec_write_dos(core, MPSR, 0);
	meson_amvdec_write_dos(core, CPSR, 0);
	for (i = 0; i < 1000; i++) {
		if (!(meson_amvdec_read_dos(core, IMEM_DMA_CTRL) & 0x8000))
			break;
		udelay(10);
	}
	for (i = 0; i < 1000; i++) {
		if (!(meson_amvdec_read_dos(core, LMEM_DMA_CTRL) & 0x8000))
			break;
		udelay(10);
	}
}

/* Point the VLD FIFO at the stream ring, empty */
static void codec_vc1_tee_ring_init(struct codec_vc1_tee *m)
{
	struct amvdec_core *core = m->sess->core;
	u32 start = m->ring_paddr;

	m->wp = 0;
	meson_amvdec_write_dos(core, VLD_MEM_VIFIFO_CONTROL, 0);
	meson_amvdec_write_dos(core, VLD_MEM_VIFIFO_WRAP_COUNT, 0);
	meson_amvdec_write_dos(core, POWER_CTL_VLD, BIT(4));
	meson_amvdec_write_dos(core, VLD_MEM_VIFIFO_START_PTR, start);
	meson_amvdec_write_dos(core, VLD_MEM_VIFIFO_CURR_PTR, start);
	meson_amvdec_write_dos(core, VLD_MEM_VIFIFO_END_PTR,
			       start + VC1_TEE_RING_SIZE - 8);
	meson_amvdec_write_dos_bits(core, VLD_MEM_VIFIFO_CONTROL, 1);
	meson_amvdec_clear_dos_bits(core, VLD_MEM_VIFIFO_CONTROL, 1);
	meson_amvdec_write_dos(core, VLD_MEM_VIFIFO_BUF_CNTL, MEM_BUFCTRL_MANUAL);
	meson_amvdec_write_dos(core, VLD_MEM_VIFIFO_WP, start);
	meson_amvdec_write_dos_bits(core, VLD_MEM_VIFIFO_BUF_CNTL, 1);
	meson_amvdec_clear_dos_bits(core, VLD_MEM_VIFIFO_BUF_CNTL, 1);
	/*
	 * FIFO count 2 and fill level 8, as the Amlogic driver sets them, and
	 * the 64-bit byte swap of the stream (endian 7).
	 */
	meson_amvdec_write_dos_bits(core, VLD_MEM_VIFIFO_CONTROL,
				    (2 << MEM_FIFO_CNT_BIT) | (8 << 18) |
				    MEM_FILL_ON_LEVEL | (7 << 3) |
				    MEM_CTRL_FILL_EN | MEM_CTRL_EMPTY_EN);
}

/*
 * Reset the decoder engines, set up the host protocol and release the
 * processor on an empty stream ring. Reload the microcode first if a
 * picture failed.
 */
static int codec_vc1_tee_run(struct codec_vc1_tee *m)
{
	struct amvdec_session *sess = m->sess;
	struct amvdec_core *core = sess->core;
	unsigned int i;
	int ret;

	codec_vc1_tee_halt(core);
	if (m->reload) {
		ret = meson_amvdec_tee_load(core, sess->fmt_out->tee_format,
					    AMVDEC_TEE_CORE_VDEC, false);
		if (ret)
			return ret;
		m->reload = false;
	}

	meson_amvdec_write_dos(core, DOS_SW_RESET0, BIT(7) | BIT(6) | BIT(4));
	meson_amvdec_write_dos(core, DOS_SW_RESET0, 0);
	meson_amvdec_read_dos(core, DOS_SW_RESET0);
	meson_amvdec_write_dos(core, DOS_SW_RESET0, BIT(7) | BIT(6) | BIT(4));
	meson_amvdec_write_dos(core, DOS_SW_RESET0, 0);
	meson_amvdec_write_dos(core, DOS_SW_RESET0, BIT(9) | BIT(8));
	meson_amvdec_write_dos(core, DOS_SW_RESET0, 0);

	codec_vc1_tee_ring_init(m);

	meson_amvdec_write_dos(core, VC1_FORMAT, m->wmv3 ? VC1_TEE_FORMAT_WMV3 :
						       VC1_TEE_FORMAT_WVC1);
	meson_amvdec_write_dos(core, MEM_OFFSET_REG,
			       (u32)m->ws_paddr - VC1_TEE_WORKSPACE_BASE);
	meson_amvdec_write_dos(core, PSCALE_CTRL, 0);
	meson_amvdec_write_dos(core, VC1_SOS_COUNT, 0);
	meson_amvdec_write_dos(core, VC1_BUFFERIN, 0);
	meson_amvdec_write_dos(core, VC1_BUFFEROUT, VC1_TEE_DRV_VER);
	meson_amvdec_write_dos(core, ASSIST_MBOX1_CLR_REG, 1);
	meson_amvdec_write_dos(core, ASSIST_MBOX1_MASK, 1);
	if (sess->pixfmt_cap == V4L2_PIX_FMT_NV12M)
		meson_amvdec_write_dos_bits(core, MDEC_PIC_DC_CTRL, BIT(17));
	meson_amvdec_clear_dos_bits(core, MDEC_PIC_DC_CTRL, BIT(16));
	meson_amvdec_write_dos(core, CANVAS_BUF_REG, 0);
	meson_amvdec_write_dos(core, ANC0_CANVAS_REG, 0);
	meson_amvdec_write_dos(core, ANC1_CANVAS_REG, 0);
	meson_amvdec_write_dos(core, DECODE_STATUS, 0);
	meson_amvdec_write_dos(core, VC1_PIC_INFO, 0);
	meson_amvdec_write_dos(core, DEBUG_REG1, 0);
	meson_amvdec_write_dos(core, DEBUG_REG2, 0);
	meson_amvdec_write_dos(core, VC1_DEBUG_FLAG, 0);

	for (i = 0; i < VC1_TEE_SLOTS; i++)
		m->slot_vb[i] = -1;
	m->anchor_new = -1;
	m->anchor_old = -1;
	m->headers_valid = false;
	m->decoding = false;
	m->irqs = 0;

	dma_wmb();
	meson_amvdec_write_dos(core, DOS_SW_RESET0, BIT(12) | BIT(11));
	meson_amvdec_write_dos(core, DOS_SW_RESET0, 0);
	meson_amvdec_read_dos(core, DOS_SW_RESET0);
	meson_amvdec_write_dos(core, MPSR, 1);
	m->running = true;
	dev_dbg(core->dev, "vc1 tee: started (%s), workspace %pad ring %pad\n",
		m->wmv3 ? "wmv3" : "wvc1", &m->ws_paddr, &m->ring_paddr);
	return 0;
}

static u32 codec_vc1_tee_ring_free(struct codec_vc1_tee *m)
{
	struct amvdec_core *core = m->sess->core;
	u32 rp = meson_amvdec_read_dos(core, VLD_MEM_VIFIFO_RP) - m->ring_paddr;

	if (rp >= VC1_TEE_RING_SIZE)
		rp = 0;
	return (rp + VC1_TEE_RING_SIZE - m->wp - 1) % VC1_TEE_RING_SIZE;
}

static void codec_vc1_tee_ring_write(struct codec_vc1_tee *m, const u8 *data,
				     u32 size)
{
	u32 first = min(size, VC1_TEE_RING_SIZE - m->wp);

	memcpy(m->ring_vaddr + m->wp, data, first);
	if (size > first)
		memcpy(m->ring_vaddr, data + first, size - first);
	m->wp = (m->wp + size) % VC1_TEE_RING_SIZE;
}

static void codec_vc1_tee_ring_zero(struct codec_vc1_tee *m, u32 size)
{
	u32 first = min(size, VC1_TEE_RING_SIZE - m->wp);

	memset(m->ring_vaddr + m->wp, 0, first);
	if (size > first)
		memset(m->ring_vaddr, 0, size - first);
	m->wp = (m->wp + size) % VC1_TEE_RING_SIZE;
}

static int codec_vc1_tee_canvas(struct amvdec_session *sess,
				struct vb2_buffer *vb, u32 *spec)
{
	struct codec_vc1_tee *m = sess->priv;
	int ret;

	if (vb->index >= VB2_MAX_FRAME)
		return -EINVAL;
	/* The helper reuses the canvases named by a non-zero spec */
	ret = meson_amvdec_canvas_nv12m_spec(sess, vb, ALIGN(sess->width, 64),
					     ALIGN(sess->height, 32),
					     &m->canvas_spec[vb->index]);
	if (!ret)
		*spec = m->canvas_spec[vb->index];
	return ret;
}

static struct vb2_buffer *codec_vc1_tee_find(struct amvdec_session *sess,
					     u64 ts)
{
	struct vb2_buffer *vb;

	vb = vb2_find_buffer(v4l2_m2m_get_dst_vq(sess->m2m_ctx), ts);
	if (vb == &sess->request_job.dst->vb2_buf)
		return NULL;
	return vb;
}

static u32 codec_vc1_tee_ref(struct amvdec_session *sess, struct vb2_buffer *vb)
{
	u32 spec;

	if (!vb || codec_vc1_tee_canvas(sess, vb, &spec))
		return VC1_TEE_NONE;
	return spec;
}

static struct vb2_buffer *codec_vc1_tee_vb(struct amvdec_session *sess, int index)
{
	if (index < 0)
		return NULL;
	return vb2_get_buffer(v4l2_m2m_get_dst_vq(sess->m2m_ctx), index);
}

/* Give a firmware buffer slot back to the microcode */
static void codec_vc1_tee_release(struct codec_vc1_tee *m, int vb_index)
{
	struct amvdec_core *core = m->sess->core;
	unsigned int i;

	for (i = 0; i < VC1_TEE_SLOTS; i++) {
		if (m->slot_vb[i] != vb_index)
			continue;
		meson_amvdec_write_dos(core, VC1_BUFFERIN, ~BIT(i));
		m->slot_vb[i] = -1;
	}
}

/* Pick the firmware slot of the destination: never one of a reference */
static int codec_vc1_tee_slot(struct codec_vc1_tee *m, int dst, int fwd, int bwd)
{
	unsigned int i;

	for (i = 0; i < VC1_TEE_SLOTS; i++)
		if (m->slot_vb[i] == dst)
			return i;
	for (i = 0; i < VC1_TEE_SLOTS; i++)
		if (m->slot_vb[i] < 0)
			goto found;
	for (i = 0; i < VC1_TEE_SLOTS; i++) {
		int vb = m->slot_vb[i];

		if (vb != fwd && vb != bwd && vb != m->anchor_new &&
		    vb != m->anchor_old)
			goto found;
	}
	return -EBUSY;
found:
	m->slot_vb[i] = dst;
	return i;
}

/* Hand the microcode the buffers of the picture being decoded */
static void codec_vc1_tee_program(struct codec_vc1_tee *m)
{
	struct amvdec_core *core = m->sess->core;

	/*
	 * The canvas table of the older host protocol, one word per slot in
	 * AV_SCRATCH_0..3, as the Amlogic driver still fills it.
	 */
	meson_amvdec_write_dos(core, AV_SCRATCH_0 + 4 * m->slot,
			       m->canvas_buf >> 8);
	meson_amvdec_write_dos(core, CANVAS_BUF_REG, m->canvas_buf);
	meson_amvdec_write_dos(core, ANC0_CANVAS_REG, m->anc0);
	meson_amvdec_write_dos(core, ANC1_CANVAS_REG, m->anc1);
}

static void codec_vc1_tee_done(struct codec_vc1_tee *m, bool error)
{
	struct amvdec_session *sess = m->sess;

	if (error)
		sess->request_job.error = true;
	meson_amvdec_request_signal(sess, m->dst);
}

static void codec_vc1_tee_field_done(struct work_struct *work)
{
	struct codec_vc1_tee *m = container_of(work, struct codec_vc1_tee,
					       field_done);

	codec_vc1_tee_done(m, false);
}

static void codec_vc1_tee_timeout(struct work_struct *work)
{
	struct codec_vc1_tee *m = container_of(to_delayed_work(work),
					       struct codec_vc1_tee, timeout);
	struct amvdec_core *core = m->sess->core;

	if (!atomic_xchg(&m->busy, 0))
		return;
	dev_warn(core->dev,
		 "vc1 tee: picture timed out: status %u bufferout %x pic_info %x rp %x wp %x\n",
		 meson_amvdec_read_dos(core, DECODE_STATUS),
		 meson_amvdec_read_dos(core, VC1_BUFFEROUT),
		 meson_amvdec_read_dos(core, VC1_PIC_INFO),
		 meson_amvdec_read_dos(core, VLD_MEM_VIFIFO_RP),
		 meson_amvdec_read_dos(core, VLD_MEM_VIFIFO_WP));
	codec_vc1_tee_halt(core);
	m->running = false;
	m->reload = true;
	codec_vc1_tee_done(m, true);
}

/* Bytes of the start code a picture needs in front of its data, or 0 */
static u8 codec_vc1_tee_prefix(const u8 *data, u32 bytes,
			       const struct v4l2_ctrl_vc1_picture_layer *pic)
{
	if (bytes >= 4 && !data[0] && !data[1] && data[2] == 1)
		return 0;
	if (pic->fcm == V4L2_VC1_FCM_FIELD_INTERLACE &&
	    (pic->flags & V4L2_VC1_PICTURE_LAYER_FLAG_SECOND_FIELD))
		return VC1_SC_FIELD;
	return VC1_SC_FRAME;
}

/*
 * Append one picture or field to the stream. The destination is the
 * CAPTURE buffer of the request; the references are found by their
 * timestamps.
 */
int meson_amvdec_codec_vc1_tee_feed(struct amvdec_session *sess,
				    struct vb2_buffer *vb)
{
	struct codec_vc1_tee *m = sess->priv;
	struct amvdec_core *core = sess->core;
	const struct v4l2_ctrl_vc1_sequence *seq;
	const struct v4l2_ctrl_vc1_entrypoint_header *ep;
	const struct v4l2_ctrl_vc1_picture_layer *pic;
	struct vb2_buffer *dst, *fwd = NULL, *bwd = NULL;
	u32 bytes = vb2_get_plane_payload(vb, 0);
	const u8 *data = vb2_plane_vaddr(vb, 0);
	u8 headers[VC1_TEE_HEADERS_MAX];
	struct vc1_tee_bits b = { .buf = headers, .max = sizeof(headers) };
	u8 chunk[VC1_WMV3_CHUNK_SIZE];
	bool second, field, new_headers, wmv3;
	struct v4l2_ctrl *ctrl;
	u32 spec, need;
	u8 prefix;
	int slot, ret;

	if (!m || !data || !bytes || !sess->request_job.dst)
		return -EINVAL;

	ctrl = v4l2_ctrl_find(&sess->ctrl_handler, V4L2_CID_STATELESS_VC1_SEQUENCE);
	seq = ctrl->p_cur.p_vc1_sequence;
	ctrl = v4l2_ctrl_find(&sess->ctrl_handler,
			      V4L2_CID_STATELESS_VC1_ENTRYPOINT_HEADER);
	ep = ctrl->p_cur.p_vc1_entrypoint_header;
	ctrl = v4l2_ctrl_find(&sess->ctrl_handler,
			      V4L2_CID_STATELESS_VC1_PICTURE_LAYER);
	pic = ctrl->p_cur.p_vc1_picture_layer;

	if (seq->profile == V4L2_VC1_PROFILE_COMPLEX ||
	    seq->profile > V4L2_VC1_PROFILE_ADVANCED)
		return -EOPNOTSUPP;
	wmv3 = seq->profile != V4L2_VC1_PROFILE_ADVANCED;
	/* No interlacing, and a 24-bit size field in the WMV3 framing */
	if (wmv3 && (pic->fcm != V4L2_VC1_FCM_PROGRESSIVE || bytes >= SZ_16M))
		return -EINVAL;
	if (DIV_ROUND_UP(ep->coded_width, 16) > DIV_ROUND_UP(sess->width, 16) ||
	    DIV_ROUND_UP(ep->coded_height, 16) > DIV_ROUND_UP(sess->height, 16))
		return -EINVAL;

	/* The stream mode of the microcode is chosen when it starts */
	if (m->running && m->wmv3 != wmv3)
		m->running = false;
	if (!m->running) {
		m->wmv3 = wmv3;
		ret = codec_vc1_tee_run(m);
		if (ret) {
			dev_err(core->dev, "vc1 tee: firmware start failed: %d\n", ret);
			m->reload = true;
			return ret;
		}
	}

	field = pic->fcm == V4L2_VC1_FCM_FIELD_INTERLACE;
	second = field && (pic->flags & V4L2_VC1_PICTURE_LAYER_FLAG_SECOND_FIELD);

	new_headers = !m->headers_valid || memcmp(&m->seq, seq, sizeof(*seq)) ||
		      memcmp(&m->ep, ep, sizeof(*ep));
	if (wmv3) {
		/*
		 * As the Amlogic player does, the sequence header also goes
		 * in front of every I picture, the entry points of the
		 * stream.
		 */
		if (new_headers || pic->ptype == V4L2_VC1_PICTURE_TYPE_I)
			b.len = vc1_wmv3_sequence(headers, seq, ep);
		vc1_wmv3_chunk(chunk, VC1_WMV3_FRAME, bytes);
		prefix = 0;
	} else {
		if (new_headers && !second) {
			vc1_tee_sequence(&b, seq);
			vc1_tee_entrypoint(&b, seq, ep);
			if (b.len >= b.max)
				return -EINVAL;
		}
		prefix = codec_vc1_tee_prefix(data, bytes, pic);
	}

	need = b.len + (wmv3 ? 2 * sizeof(chunk) : 0) + (prefix ? 4 : 0) +
	       bytes + 4 + VC1_TEE_PADDING;
	if (codec_vc1_tee_ring_free(m) < need) {
		dev_dbg(core->dev, "vc1 tee: stream ring full\n");
		return -EAGAIN;
	}

	/* Destination, its firmware slot and the references */
	dst = &sess->request_job.dst->vb2_buf;
	if (pic->ptype == V4L2_VC1_PICTURE_TYPE_P ||
	    pic->ptype == V4L2_VC1_PICTURE_TYPE_B)
		fwd = codec_vc1_tee_find(sess, pic->forward_ref_ts);
	if (pic->ptype == V4L2_VC1_PICTURE_TYPE_B)
		bwd = codec_vc1_tee_find(sess, pic->backward_ref_ts);

	slot = codec_vc1_tee_slot(m, dst->index, fwd ? fwd->index : -1,
				  bwd ? bwd->index : -1);
	if (slot < 0)
		return slot;
	ret = codec_vc1_tee_canvas(sess, dst, &spec);
	if (ret)
		return ret;

	m->dst = sess->request_job.dst;
	m->slot = slot;
	m->canvas_buf = (spec << 8) | slot;
	if (pic->ptype == V4L2_VC1_PICTURE_TYPE_B) {
		/* Forward anchor in ANC0, backward anchor in ANC1 */
		m->anc0 = codec_vc1_tee_ref(sess, fwd ? fwd :
				codec_vc1_tee_vb(sess, m->anchor_old));
		m->anc1 = codec_vc1_tee_ref(sess, bwd ? bwd :
				codec_vc1_tee_vb(sess, m->anchor_new));
	} else {
		/* Latest anchor in ANC0, the one before in ANC1 */
		m->anc0 = codec_vc1_tee_ref(sess, fwd ? fwd :
				codec_vc1_tee_vb(sess, m->anchor_new));
		m->anc1 = codec_vc1_tee_ref(sess,
				codec_vc1_tee_vb(sess, m->anchor_old));
	}
	m->first_field = field && !second;
	m->second_field = second;
	m->anchor = pic->ptype == V4L2_VC1_PICTURE_TYPE_I ||
		    pic->ptype == V4L2_VC1_PICTURE_TYPE_P;
	m->decoding = false;

	if (new_headers && !second) {
		m->seq = *seq;
		m->ep = *ep;
		m->headers_valid = true;
	}
	if (b.len)
		codec_vc1_tee_ring_write(m, headers, b.len);
	if (wmv3)
		codec_vc1_tee_ring_write(m, chunk, sizeof(chunk));
	if (prefix) {
		const u8 sc[4] = { 0, 0, 1, prefix };

		codec_vc1_tee_ring_write(m, sc, sizeof(sc));
	}
	codec_vc1_tee_ring_write(m, data, bytes);
	if (wmv3) {
		/* An empty frame chunk closes the picture */
		vc1_wmv3_chunk(chunk, VC1_WMV3_FRAME, 0);
		codec_vc1_tee_ring_write(m, chunk, sizeof(chunk));
	} else if (vc1_tee_end_sc && !m->first_field) {
		/* The second field follows the first one directly */
		const u8 sc[4] = { 0, 0, 1, vc1_tee_end_sc };

		codec_vc1_tee_ring_write(m, sc, sizeof(sc));
	}
	m->end = m->wp;
	codec_vc1_tee_ring_zero(m, ALIGN(m->wp + VC1_TEE_PADDING,
					 VC1_TEE_RING_ALIGN) - m->wp);

	dev_dbg(core->dev,
		"vc1 tee: feed type=%u fcm=%u second=%u bytes=%u headers=%u dst=%u slot=%d canvas=%08x anc0=%08x anc1=%08x\n",
		pic->ptype, pic->fcm, second, bytes, b.len, dst->index, slot,
		m->canvas_buf, m->anc0, m->anc1);

	if (!m->first_field) {
		atomic_set(&m->busy, 1);
		schedule_delayed_work(&m->timeout,
				      msecs_to_jiffies(VC1_TEE_TIMEOUT_MS));
	}

	codec_vc1_tee_program(m);
	dma_wmb();
	meson_amvdec_write_dos(core, VLD_MEM_VIFIFO_WP, m->ring_paddr + m->wp);
	/* Let a microcode waiting since the last picture go on */
	meson_amvdec_write_dos(core, DECODE_STATUS, 0);

	/*
	 * The first field of a field pair is complete only when the second
	 * one is in: the microcode reports the frame. Retire its request now
	 * so that the one of the second field can come.
	 */
	if (m->first_field)
		schedule_work(&m->field_done);
	return 0;
}

/*
 * Whether the stream DMA has fetched all the data of the picture being
 * decoded: the microcode cannot have reached the start code which closes
 * the picture before that.
 */
static bool codec_vc1_tee_fetched(struct codec_vc1_tee *m, u32 rp)
{
	u32 to_wp = (m->wp + VC1_TEE_RING_SIZE - rp) % VC1_TEE_RING_SIZE;
	u32 end_to_wp = (m->wp + VC1_TEE_RING_SIZE - m->end) % VC1_TEE_RING_SIZE;

	return to_wp <= end_to_wp;
}

static irqreturn_t codec_vc1_tee_isr(struct amvdec_session *sess)
{
	return IRQ_WAKE_THREAD;
}

/* The picture being decoded is complete */
static void codec_vc1_tee_picture_done(struct codec_vc1_tee *m, const char *how)
{
	struct amvdec_core *core = m->sess->core;
	int dst = m->dst->vb2_buf.index;

	cancel_delayed_work(&m->timeout);
	m->decoding = false;

	/* Track the anchors; B and BI pictures give their slot back now */
	if (m->anchor) {
		if (m->anchor_old >= 0 && m->anchor_old != dst)
			codec_vc1_tee_release(m, m->anchor_old);
		if (m->anchor_new != dst)
			m->anchor_old = m->anchor_new;
		m->anchor_new = dst;
	} else {
		codec_vc1_tee_release(m, dst);
	}

	dev_dbg(core->dev, "vc1 tee: picture done (%s) slot %u anchor %u errors %u\n",
		how, m->slot, m->anchor,
		meson_amvdec_read_dos(core, VC1_ERROR_COUNT));
	/* T7 and later: the decoder wrote the private frame of the buffer */
	meson_amvdec_shadow_to_capture(m->sess, &m->dst->vb2_buf, dst);
	codec_vc1_tee_done(m, false);
}

static irqreturn_t codec_vc1_tee_threaded_isr(struct amvdec_session *sess)
{
	struct codec_vc1_tee *m = sess->priv;
	struct amvdec_core *core = sess->core;
	u32 status, reg, dbg, info, rp;

	meson_amvdec_write_dos(core, ASSIST_MBOX1_CLR_REG, 1);
	if (!m)
		return IRQ_HANDLED;

	dbg = meson_amvdec_read_dos(core, DEBUG_REG1);
	if (dbg) {
		dev_dbg(core->dev, "vc1 tee: firmware debug %x: %x\n", dbg,
			meson_amvdec_read_dos(core, DEBUG_REG2));
		meson_amvdec_write_dos(core, DEBUG_REG1, 0);
		return IRQ_HANDLED;
	}

	status = meson_amvdec_read_dos(core, DECODE_STATUS);
	reg = meson_amvdec_read_dos(core, VC1_BUFFEROUT);
	info = meson_amvdec_read_dos(core, VC1_PIC_INFO);
	rp = meson_amvdec_read_dos(core, VLD_MEM_VIFIFO_RP) - (u32)m->ring_paddr;
	m->irqs++;
	dev_dbg(core->dev, "vc1 tee: irq %u status %u bufferout %x pic_info %x type %u rp %x wp %x end %x\n",
		m->irqs, status, reg, info,
		meson_amvdec_read_dos(core, VC1_PIC_TYPE), rp, m->wp, m->end);

	switch (status) {
	case DECODE_STATUS_SEQ_HEADER_DONE:
		dev_dbg(core->dev, "vc1 tee: sequence %ux%u interlace %u\n",
			info & 0x3fff, (info >> 14) & 0x3fff, (info >> 28) & 1);
		break;
	case DECODE_STATUS_PARAM_CHECK:
		/*
		 * The start code after the picture: it has been decoded. The
		 * microcode reports no picture header for the second field of
		 * a field pair, and stops at its field start code as well.
		 */
		if ((m->decoding || m->second_field) &&
		    codec_vc1_tee_fetched(m, rp) && atomic_xchg(&m->busy, 0))
			codec_vc1_tee_picture_done(m, "start code");
		break;
	case DECODE_STATUS_BUF_INVALID:
		codec_vc1_tee_program(m);
		break;
	case DECODE_STATUS_PIC_SKIPPED:
		if (atomic_xchg(&m->busy, 0)) {
			cancel_delayed_work(&m->timeout);
			m->decoding = false;
			dev_dbg(core->dev, "vc1 tee: picture skipped\n");
			codec_vc1_tee_done(m, true);
		}
		break;
	case DECODE_STATUS_PIC_HEADER_DONE:
		/* VC1_BUFFEROUT holds the picture before this one */
		if (reg)
			dev_dbg(core->dev, "vc1 tee: reported slot %u type %u bi %u\n",
				BUFFEROUT_INDEX(reg), BUFFEROUT_TYPE(reg),
				!!(reg & BUFFEROUT_BI));
		/* Name the buffers, then let the microcode decode the picture */
		codec_vc1_tee_program(m);
		m->decoding = true;
		break;
	default:
		if (reg && m->decoding && BUFFEROUT_INDEX(reg) == m->slot &&
		    atomic_xchg(&m->busy, 0))
			codec_vc1_tee_picture_done(m, "bufferout");
		break;
	}

	meson_amvdec_write_dos(core, DECODE_STATUS, 0);
	return IRQ_HANDLED;
}

struct amvdec_codec_ops meson_amvdec_codec_vc1_tee_ops = {
	.start = codec_vc1_tee_start,
	.stop = codec_vc1_tee_stop,
	.isr = codec_vc1_tee_isr,
	.threaded_isr = codec_vc1_tee_threaded_isr,
};
