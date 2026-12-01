#ifndef __kahto_h__
#define __kahto_h__
#include <stdlib.h> // malloc, pthread_t
#include <stdint.h> // uint32_t

#define kahto_notype 0
#define kahto_i1  (1 + 0)
#define kahto_i2  (1 + 1)
#define kahto_i4  (1 + 2)
#define kahto_i8  (1 + 4)

#define kahto_u1  (6 + 0)
#define kahto_u2  (6 + 1)
#define kahto_u4  (6 + 2)
#define kahto_u8  (6 + 4)

#define kahto_f4  (9 + 2)
#define kahto_f8  (9 + 4)
#define kahto_f10 (9 + 8)

/* returns some of the enumerations above according to the data type */
#define kahto_type(a) ((int)(                                                  \
		sizeof(a)/2 + (           /* enumeration is datasize/2 + identifier */ \
			(typeof(a))1.5 == 1 ? /* integer or floating point number */       \
			(typeof(a))(-1) < 0 ? /* signed or unsigned integer */             \
			1 : 6 : 9)))          /* identifiers for signed, unsigned and floating point respectively */

extern const unsigned char kahto_sizes[];

/* To zoom axis to some piece of data, set axis->range_isset = kahto_range_isset */
#define kahto_minbit 1
#define kahto_maxbit 2
#define kahto_range_isset (kahto_minbit|kahto_maxbit)
#define kahto_automatic -9010 // assumed to be negative

#define kahto_rgb(r, g, b) (0xff<<24 | (r)<<16 | (g)<<8 | (b)<<0)

#define __kahto_version_in_program 56
extern const int __kahto_version_in_library;

extern unsigned *kahto_colorschemes[];
extern int kahto_ncolors[];
extern int kahto_default_width, kahto_default_height;

enum kahto_linestyle_e {
	kahto_line_none_e,
	kahto_line_normal_e,
	kahto_line_dashed_e,
	kahto_line_bresenham_xiaolin_e, // this works with zvalues, unlike normal_e
	kahto_line_experimental_e,
};

#define kahto_line_fast_e kahto_line_bresenham_xiaolin_e

/* fixed order means that changing the order of the fields will be avoided in future updates.
   Therefore, one can quite safely fill the struct by using a named reference only once in the fixed order.
   E.g. struct kahto_markerstyle mstyle = {.marker="x", 0.01,};
   */

struct kahto_marker {
	unsigned char *bmap;
	short w, h, pixelsize;
};

struct kahto_linestyle {
	enum kahto_linestyle_e style; // 1. fixed order
	float thickness;              // 2. fixed order
	unsigned color;
	float *pattern;   // 1. fixed order
	int patternlen;   // 2. fixed order
	unsigned *colors; // 3. fixed order. If given, must be the same length as pattern (default 2)
	int align; // (y = 0, thickness = 3) => y:={-1,0,1} (align = 0), y:={-2,-1,0} (align = -1), y:={0,1,2} (align = 1)
};

struct kahto_markerstyle {
	const char* marker;	// 1. fixed order
	float size;		// 2. fixed order
	float nofill;	// 3. fixed order
	int literal:1, count:1,
		size_in_xaxisunit:1, size_in_yaxisunit:1; // size x equals the distance from 0 to x in the axis
	unsigned color;
};

enum kahto_arrowstyle_e {kahto_arrowstyle_none, kahto_arrowstyle_triangle};

struct kahto_arrowstyle {
	enum kahto_arrowstyle_e style;
	float length, angle_grad;
	unsigned color;
	char as_fraction_of_line;
};

struct kahto_tickerdata_linear {
	int nticks, // must be first
		baseten;
	double step, min, base, target_nticks;
	short nsubticks;
	char coef_omit, coef_newline;
};

struct kahto_tickerdata_log {
	int nticks; // must be first
	float base;
	int ro_ilogmin, ro_ilogmax;
};

struct kahto_tickerdata_datetime {
	int nticks, // must be first
		step;
	double target_nticks;
	long min;
	const char *form;
};

struct kahto_tickerdata_arbitrary {
	int nticks, // must be first
		nsubticks;
	double *ticks, *subticks;
	union {
		const char **c;
		char **m;
	} labels;
	double min, max; // only used with relcoord
};

struct kahto_tickerdata_common { // only used to access shared members
	int nticks;
};

union kahto_tickerdata { // kahto_tickerdata_common defines how each struct must begin
	struct kahto_tickerdata_common common;
	struct kahto_tickerdata_linear lin;
	struct kahto_tickerdata_log log;
	struct kahto_tickerdata_datetime datetime;
	struct kahto_tickerdata_arbitrary arb;
};

enum kahto_tickere {kahto_ticker_linear, kahto_ticker_log, kahto_ticker_datetime, kahto_ticker_arbitrary};

struct kahto_ticks {
	struct kahto_axis *axis;

	enum kahto_tickere species;
	void (*init)(struct kahto_ticks *this, double min, double max);
	double (*get_tick)(struct kahto_ticks *this, int ind, char **label, int sizelabel);
	int (*get_maxn_subticks)(struct kahto_ticks *this);
	int (*get_subticks)(struct kahto_ticks *this, float *out);
	union kahto_tickerdata tickerdata;
	int integers_only;

	/* variable1: variable for minor ticks */
	unsigned color, color1;
	float length, length1;

	struct kahto_linestyle linestyle, gridstyle, linestyle1, gridstyle1;

	int visible, visible_labels;
	float xyalign_text[2];
	float rowheight, rotation_grad;

	int ro_lines[2], ro_lines1[2], ro_labelarea[4];
};

enum kahto_feature {kahto_position_e, kahto_color_e, kahto_alpha_e};

/* if axis->visible == kahto_visible_layout,
   room for axis is preserved in layout but axis is not drawn */
#define kahto_visible_layout -1

struct kahto_axis {
	struct kahto_figure *figure;
	signed char direction, outside, visible, logscale; // direction: 'x' or 'y'
	float pos;
	double min, max,
		   center; // works only for coloraxis
	int range_isset;
	enum kahto_feature feature;
	struct kahto_ticks *ticks;
	struct kahto_axistext **text;
	int ntexts, memtext;

	struct kahto_linestyle linestyle;

	float po[2]; // parallel and orthogonal lengths if this is a coloraxis
	unsigned char *cmap;
	int reverse_cmap;
	/* │ <----------------ro_area[]----------------> │
	   ┝━━━━━━━━━━━━━━━━━━┯━━━━━━━┯━━━━━━━━━━━━━━━━━━┥
	   │  ro_margin_   minmax   minmax  ro_margin_   │
	   │  minmax[0]    pos[0]   pos[1]  minmax[1]    │
	   */
	int ro_area[4]; // area of the finitely thick line
	int ro_margin_minmax[2];
	int ro_minmaxpos[2];
	double ro_pix_per_unit; // Linear scale only. How many pixels from 0 to 1.
};

enum axistext_type {kahto_axistext_other, kahto_axistext_label, kahto_axistext_tickmul};

struct kahto_axistext {
	struct kahto_axis *axis;
	union {
		char *m;
		const char *c;
	} text;
	enum axistext_type type;
	int owner;
	float pos, rowheight, rotation_grad;
	float hvalign[2];
	int ro_area[4];
};

enum kahto_coords_reference {kahto_dataarea_e, kahto_figurearea_e};
enum kahto_fill {kahto_no_fill_e, kahto_fill_bg_e, kahto_fill_color_e};
enum kahto_placement {kahto_placement_none, kahto_placement_first, kahto_placement_singlemaxdist};
enum kahto_topixels_reference {
	kahto_topix_total_height=1, kahto_topix_total_width,
	kahto_topix_this_height, kahto_topix_this_width, kahto_topix_fixed_size,
};

struct kahto_text {
	const char *text; // const will be discarded on destroy, if owner
	float xy[2], rowheight, // fixed order until this
		  rotation_grad, hvalign[2];
	char owner;
	enum kahto_coords_reference reference;
	int ro_area[4];
};

struct kahto_data {
	void *data;
	int type;
	long length, sublength;
	short stride;
	char have_minmax, owner;
	double minmax[2];
	int n_users;
	struct kahto_data *prev, *next;
};

/* This is needed if user defines a graph->draw_marker_fun */
struct kahto_draw_data_args {
	/* Used in graph->draw_marker_fun to get the number of pixels,
	   which the marker goes to each direction from the given coordinate.
	   If this is given, the function should only fill this and return.
	   graph and fig are set in that case but not other fields. */
	int *yxyx_oversize_out;

	struct kahto_graph *graph;
	struct kahto_figure *fig;
	uint32_t *canvas;
	unsigned *canvascount;
	int ystride;
	unsigned char alpha;
	const int *xywh_limits;
	uint32_t color;
	uint32_t *colors;
	int ncolors, ipoint;

	// If sublength, then xz(y[sublength]) instead of yxz.
	// There should be a user-given drawing function in that case in graph->draw_marker_fun
	// It can be one of the functions below, or a user-defined one.
	int *yxz, sublength;
	const unsigned char *cmap;
	char reverse_cmap;

	unsigned char *bmap;
	int mapw, maph;
};

/* If draw_marker_fun = kahto_draw_boxmarker_,
   then this is graph->draw_marker_fun_args. Not mandatory. */
struct kahto_draw_boxmarker_args {
	float boxwidth, linewidth, mlinewidth;
	unsigned char mlinealpha;
};
void kahto_draw_boxmarker_5(struct kahto_draw_data_args *args);

/* If draw_marker_fun = kahto_draw_violin,
   then this is graph->draw_marker_fun_args. Not mandatory. */
struct kahto_draw_violin_args {
	float width;
	enum kahto_topixels_reference topixels_reference; // override the default
};
void kahto_draw_violin(struct kahto_draw_data_args *args);

struct kahto_graph {
	union {
		struct {
			struct kahto_data *ydata, *xdata, *zdata, *e0data, *e1data;
		} list;
		struct kahto_data *arr[5];
	} data;
	/* the rest must match with kahto_args */
	struct kahto_figure *figure;
	struct kahto_axis *yxaxis[3], *countaxis;
	char cmap_owner;
	const char *label; // 1. fixed order. The const will be discarded, if labelowner is true.
	int labelowner;    // 2. fixed order
	/* style */
	void (*draw_marker_fun)(struct kahto_draw_data_args*); // 1. fixed order
	void *draw_marker_fun_args;                            // 2. fixed order
	struct kahto_markerstyle markerstyle;	// fixed order
	struct kahto_linestyle linestyle, errstyle;	// fixed order
	struct kahto_arrowstyle arrowstyle;
	unsigned color; // overridden by style.color
	unsigned *colors, ncolors; // data repeat these colors, overrides other color settings
	unsigned char *cmap, alpha;
	int cmh_enum, icolor, zorder; // higher zorder is drawn later among this->figure->graph
	unsigned (*colormodify)(unsigned color); // return the color to use
	double xoffset; // if xdata is not given, xₙ = xoffset + n
	float scale_y_per_x;
	unsigned exact : 1, // colormesh only: Every grid cell is exactly same size. Ticks will be slightly off.
			 legend_coloronly : 1;
};

/* fixed order */
struct kahto_colorscheme {
	unsigned *colors;
	int ncolors, cmh_enum;
	char without_ends, owner;
};

struct ro_internal {
	char subfiguresize_ready;
	struct kahto_align {
		struct kahto_axis **axes;
		int naxes, owner;
		struct kahto_align *next;
	} *align_min, *align_max; // kahto_align_min
};

struct kahto_figure {
	int draw_counter, wh[2], ro_wh0[2];
	unsigned background;
	struct waylandhelper *wlh;
	char *name; /* window title (kahto_show) or filename (kahto_write_png) */
	/* For animated plot. */
	/* return 1 if something changed on the screen, -1 if animation ended, 0 if nothing changed */
	int (*update)(struct kahto_figure*, uint32_t *canvas, int ystride, long count, double elapsed);
	void *userdata;
	/* This allows user to draw arbitrary things to the figure.
	   This is called as the last thing in the drawing function. */
	void (*after_drawing)(struct kahto_figure*, uint32_t *canvas, int ystride);
	struct kahto_figure *super;
	char ro_cannot_draw : 1, ro_colors_set : 1, wh_locked;

	struct kahto_figure **subfigures;
	float (*subfigures_xywh)[4];
	int nsubfigures, memsubfigures, zorder; // zorder: higher is drawn later among peers (this->super->subfigures)
	void (*subfigures_tile)(struct kahto_figure *this),
		 (*subfigures_tile_locked_wh)(struct kahto_figure *this),
		 *subfigures_tiledata; // must be freeable

	struct kahto_axis **axis;
	int naxis, mem_axis;
	struct ttra *ttra;
	char ttra_owner;
	int ro_inner_xywh[4], ro_corner[2];
	float margin[4];
	struct kahto_graph **graph;
	int ngraph, mem_graph, icolor;
	struct kahto_data data;
	struct kahto_colorscheme colorscheme;
	struct kahto_text title;
	struct kahto_text *texts; // These do not affect the layout. Use kahto_[add_]text to modify.
	int ntexts, memtext;
	enum kahto_topixels_reference topixels_reference;
	void (*fix_too_little_space)(struct kahto_figure*);
	void (*revert_fixes)(struct kahto_figure*);
	float fontheightmul; // multiply all fontheights (rowheight) with this number
	float fracsizemul; // multiply all fractional sizes with this number
	float topixels_fixed_size; // used if topixels_reference == kahto_fixed_size

	struct legend {
		/* if legend would cover some data, its size is multiplied with scale in range [minscale,1] */
		float rowheight, symbolspace_per_rowheight, scale, minscale;
		int ro_xywh[4], ro_text_left,  *ro_datay, ro_datay_len;
		float posx, posy, hvalign[2];
		struct kahto_linestyle borderstyle;
		enum kahto_fill fill;
		unsigned fillcolor;
		enum kahto_placement placement;
		/* if visible == 3 (can be set as -1), legend is drawn only if it doesn't cover any data
		   ro_cannot_draw == 3: covers data */
		unsigned char coloronly:1, visible:2, ro_cannot_draw:2;
	} legend;

	struct kahto_async *async;
	struct ro_internal *ro_internal;
};

struct kahto_videoargs {
	int w, h;
	float fps;
	char *preset; // default = slow
};

struct kahto_audioargs {
	int samplerate, bitrate;
	char nchannels;
};

typedef struct kahto_video kahto_video;

struct kahto_videohelper {
	kahto_video *video;
	struct kahto_figure *fig;
	uint32_t *canvas;
	int ystride;
	char lockmem;
};

struct kahto_videohelper* kahto_start_video
(struct kahto_figure*, const char *filename, struct kahto_videoargs*, struct kahto_audioargs*);
void kahto_end_video(struct kahto_videohelper *vh);
/* lower level: no figure needed */
kahto_video* kahto_video_new(const char *filename, struct kahto_videoargs*, struct kahto_audioargs*);
int kahto_destroy_video(kahto_video *video);
int kahto_write_videoframe(kahto_video *restrict video, uint32_t *argb);
int kahto_write_audio(kahto_video *restrict video, short **indata, int ndata);
void kahto_write_audio_silence(kahto_video *restrict video, float time);
void kahto_sync_time_video_audio(kahto_video *restrict video, uint32_t *canvas);

struct kahto_args {
	void *ydata, *xdata, *zdata, *edata0, *edata1;
	int kahto_ytype, kahto_xtype, kahto_ztype, e0type, e1type; // unspecified eXtype is assumed equal to kahto_ytype
	long kahto_len, kahto_ylen, kahto_xlen; // xlen and ylen are for colormesh
	short ystride, xstride, zstride, e0stride, e1stride;
	int ysublength; // if given, also draw_marker_fun must be given
	double minmax[5][2];
	char have_minmax[5], // bits: kahto_minbit, kahto_maxbit
		 yxzowner[5];
	enum kahto_feature zfeature; // = color
	struct kahto_figure **figureptr;
	/* below must match with kahto_graph */
	struct kahto_figure *figure;
	struct kahto_axis *yaxis, *xaxis, *caxis, *countaxis; // yaxis must stay first
	char cmap_owner;
	const char *label; // 1. fixed order. The const will be discarded, if labelowner is true.
	int labelowner;    // 2. fixed order; Copied, if owner = -1.

	void (*draw_marker_fun)(struct kahto_draw_data_args*);
	void *draw_marker_fun_args; // will be in kahto_draw_data_args
	struct kahto_markerstyle markerstyle;
	struct kahto_linestyle
		linestyle, errstyle;
	struct kahto_arrowstyle arrowstyle;
	unsigned color;
	unsigned *colors, ncolors; // data repeat these colors, overrides other color settings
	unsigned char *cmap, alpha;
	int cmh_enum, icolor, zorder; // higher zorder is drawn later among this->figure->graph
	unsigned (*colormodify)(unsigned color); // return the color to use
	double xoffset;
	float scale_y_per_x;
	unsigned exact : 1, // only needed with colormesh
			 legend_coloronly : 1;
	/* above must match with kahto_graph */

	double caxis_center; // datavalue that evaluates to center color of cmap

	/* Excecuted in kahto_plot_args before anything else is done.
	   Intended for changing the default arguments. */
	void (*argsfun)(struct kahto_args*);
	void *userdata; // if argsfun needs some data

	/* if ystride > 1, plot the skipped data with the same stride The number of graphs equals ystride. */
	char plot_interlazed_y;
	union {
		const char **c;
		char **m;
	} labels; // a different label for each data for interlazed plots
};

/* To change the defaultargs, use the following macro before #include <kahto.h>, e.g.
#define kahto_update_defaultargs ,.linestyle.thickness = 1./400 */
#ifndef kahto_update_defaultargs
#define kahto_update_defaultargs
#endif

#define __kahto_defaultargs					\
	.markerstyle.marker = "o",				\
	.markerstyle.size = 1./70,				\
	.ystride = 1,							\
	.xstride = 1,							\
	.zstride = 1,							\
	.e0stride = 1,							\
	.e1stride = 1,							\
	.linestyle.thickness = 1./600,			\
	.errstyle.style = kahto_line_normal_e,	\
	.arrowstyle.length = 0.016,             \
	.arrowstyle.angle_grad = 40,            \
	.icolor = kahto_automatic,				\
	.errstyle.thickness = 1./600,           \
	.caxis_center = 0./0.,                  \
	.zfeature = kahto_color_e,				\
	.alpha = 255							\
	kahto_update_defaultargs

#define kahto_lineargs						\
	.linestyle.style = kahto_line_normal_e,	\
	.markerstyle.marker = NULL

#define kahto_y(y, ...) kahto_plot_inl((struct kahto_args){	\
	__kahto_defaultargs,		\
	.ydata=(y),					\
	.kahto_ytype=kahto_type(*(y)),	\
	.kahto_len=__VA_ARGS__		\
	})
#define kahto_yx(y, x, ...) kahto_plot_inl((struct kahto_args){	\
	__kahto_defaultargs,		\
	.ydata=(y),					\
	.xdata=(x),					\
	.kahto_ytype=kahto_type(*(y)),	\
	.kahto_xtype=kahto_type(*(x)),	\
	.kahto_len=__VA_ARGS__		\
	})
#define kahto_yz(y, z, ...) kahto_plot_inl((struct kahto_args){	\
	__kahto_defaultargs,		\
	.ydata=(y),					\
	.zdata=(z),					\
	.kahto_ytype=kahto_type(*(y)),	\
	.kahto_ztype=kahto_type(*(z)),	\
	.kahto_len=__VA_ARGS__		\
	})
#define kahto_yxz(y, x, z, ...) kahto_plot_inl((struct kahto_args){	\
	__kahto_defaultargs,		\
	.ydata=(y),					\
	.xdata=(x),					\
	.zdata=(z),					\
	.kahto_ytype=kahto_type(*(y)),	\
	.kahto_xtype=kahto_type(*(x)),	\
	.kahto_ztype=kahto_type(*(z)),	\
	.kahto_len=__VA_ARGS__		\
	})
/* multiple colormeshes in a superfigure does not currently work */
#define kahto_colormesh(z, ...) kahto_plot_inl((struct kahto_args){ \
	__kahto_defaultargs,        \
	.zdata=(z),                 \
	.kahto_ztype=kahto_type(*(z)),    \
	.scale_y_per_x=1,           \
	.kahto_ylen=__VA_ARGS__	    \
	})

/* If necessary, initializes a new fig->ttra or sets it from an ancestor if possible. */
struct ttra* kahto_get_ttra(struct kahto_figure *fig);
struct kahto_figure* kahto_darktheme(struct kahto_figure *fig);

struct kahto_ticks* kahto_ticks_new(struct kahto_axis *axis);
struct kahto_axis* kahto_axis_new(struct kahto_figure *figure, int x_or_y, float position);
struct kahto_axis* kahto_coloraxis_new(struct kahto_figure *figure, int x_or_y);
struct kahto_figure* kahto_figure_new();
struct kahto_figure* kahto_subfigures_new(int nrows, int ncols);
/* xsizes[ncols] defines the proportional width of each column
 * the leftover space is divided equally between all columns with 0 value:
 * i.e. {0, 0.2, 0.3, 0} -> {0.25, 0.2, 0.3, 0.25}
 * ysizes[nrows] is similar to xsizes
 * xyowner: (xowner<<0) | (yowner<<1)
 */
struct kahto_figure* kahto_subfigures_grid_new(int nrows, int ncols, float *ysizes, float *xsizes, unsigned xyowner);
#define kahto_subfigures_margin use_kahto_subfigures_gap_instead
/* if ygap < 0, it becomes the same as xgap */
struct kahto_figure* kahto_subfigures_gap(struct kahto_figure *fig, float xgap, float ygap);

/* Calling:
 *     kahto_subfigures_xyarr_new(4, (0.1, 0.1), 3, (0., 0.5, 0.2))
 * has the same effect as:
 *     float xarr[4] = {0.1, 0.1};
 *     float yarr[3] = {0, 0.5, 0.2};
 *     kahto_subfigures_grid_new(3, 4, yarr, xarr, 0)
 * parentheses are mandatory around xarr and yarr
 * numbers to xarr and yarr must be explicitely expressed as floating point: not '0' but '0.'
 */
#define kahto_expand(...) __VA_ARGS__ // used to remove parentheses: kahto_expand (a,b) -> a,b
#define kahto_subfigures_xyarr_new(xlen, xarr, ylen, yarr) \
	kahto_subfigures_grid_new(ylen, xlen,                  \
		kahto_f4arr(ylen, -1., kahto_expand yarr, -1.),    \
		kahto_f4arr(xlen, -1., kahto_expand xarr, -1.), 3)

/* Same as kahto_subfigures_xyarr_new but does not allocate memory.
   Works only with constant expressions, i.e. value known by compiler.
   Needs c23 standard to work. */
#define kahto_subfigures_sxyarr_new(xlen, xarr, ylen, yarr) \
	kahto_subfigures_grid_new(ylen, xlen,                   \
		(static float[]){kahto_expand yarr, [ylen]=0},      \
		(static float[]){kahto_expand xarr, [xlen]=0}, 0)

/*
 * This creates a subplot grid, where each figure has the same position with the corresponding number in txt.
 * For example:
 *  "1100000\n"
 *  "11--222\n"
 * To add space, use '-' or any letter below 0x30. Spaces and empty lines are ignored.
 * This allows expressing the same with a raw string literal, even when it is indented:
 * {
 *     R"(
 *     1100000
 *     11--222
 *     )";
 * }
 */
struct kahto_figure* kahto_subfigures_text_new(const char *txt);

struct kahto_figure* kahto_add_subfigures(struct kahto_figure *fig, int n);
#define kahto_for_subfigures(super, sub, action) \
	do for (int _ikahto=0; _ikahto<super->nsubfigures; _ikahto++) { \
		if (super->subfigures[_ikahto]) { \
			struct kahto_figure *sub = super->subfigures[_ikahto]; \
			action; \
		} \
	} while(0)

struct kahto_figure* kahto_plot_args(struct kahto_args *args);
static inline struct kahto_figure* kahto_plot_inl(struct kahto_args args) {
	return kahto_plot_args(&args);
}

struct kahto_figure* kahto_add_text(struct kahto_figure *figure, struct kahto_text *text); // kahto_text will be copied
#define kahto_text(figure, ...) kahto_add_text_inl(figure, (struct kahto_text){__VA_ARGS__})
static inline struct kahto_figure* kahto_add_text_inl(struct kahto_figure *figure, struct kahto_text text) {
	return kahto_add_text(figure, &text);
}

#define kahto_line(y0, x0, y1, x1, ...) kahto_line_inl(y0, x0, y1, x1, (struct kahto_args){	\
	__kahto_defaultargs,	\
	kahto_lineargs,			\
	__VA_ARGS__				\
	})

static inline struct kahto_figure* kahto_line_inl(float y0, float x0, float y1, float x1, struct kahto_args args) {
	double *buff = malloc(4*sizeof(double));
	double *ydata = buff, *xdata = buff+2;
	xdata[0] = x0;
	xdata[1] = x1;
	ydata[0] = y0;
	ydata[1] = y1;
	args.xdata = xdata;
	args.ydata = ydata;
	args.kahto_xtype = kahto_type(xdata[0]);
	args.kahto_ytype = kahto_type(ydata[0]);
	args.kahto_len = 2;
	args.yxzowner[0] = 1;
	return kahto_plot_args(&args);
}

struct kahto_axistext* kahto_axislabel(struct kahto_axis *axis, const char *label);
void kahto_ticklabels(struct kahto_axis *axis, char **labels, int howmany);
struct kahto_axis* kahto_remove_ticks(struct kahto_axis *axis);
void kahto_destroy(struct kahto_figure *figure);
void kahto_destroy_axis(struct kahto_axis *axis);
void kahto_destroy_graph(struct kahto_graph*);
struct kahto_axistext* kahto_add_axistext(struct kahto_axis *axis, struct kahto_axistext *text);
/* figure must contain all axes in subfigures or directly */
struct kahto_figure* kahto_align_min(struct kahto_figure*, struct kahto_axis **axes, int n, int listowner);
struct kahto_figure* kahto_align_max(struct kahto_figure*, struct kahto_axis **axes, int n, int listowner);

/* Available only if compiled with waylandhelper */
struct kahto_figure* kahto_show_preserve_(struct kahto_figure *figure, char *name); // returns the input
struct kahto_figure* kahto_show_preserve(struct kahto_figure *figure); // returns the input
void kahto_show_(struct kahto_figure *figure, char *name); // destroys the input
void kahto_show(struct kahto_figure *figure); // destroys the input
struct kahto_async* kahto_async_show(struct kahto_figure*);

/* Here, nameformat and optional arguments are formatted with printf-style functions.
   To disable formatting, you can do write(fig, "%s", name).
   Directories in filename are created if necessary. */
struct kahto_figure* kahto_write_png_preserve(struct kahto_figure *figure, const char *nameformat, ...); // returns the input figure
void kahto_write_png(struct kahto_figure *figure, const char *nameformat, ...); // destroys the input

/* Available only if compiled with ffmpeg enabled.
   needs to be linked separately with -lkahto-ffmpeg
   In other than async functions, function figure->update has to be defined. */
struct kahto_figure* kahto_write_mp4_preserve(struct kahto_figure *figure, const char *name, float fps); // returns the input
void kahto_write_mp4(struct kahto_figure *figure, const char *name, float fps); // destroys the input
struct kahto_async* kahto_async_write_mp4(struct kahto_figure *fig, const char *name, float fps);

/* cmap is in form [rgb]*256 */
#define kahto_colorscheme_to_cmap colorscheme_to_cmap__renamed__make_cmap_from_colorscheme
#define kahto_cmap_to_colorscheme cmap_to_colorscheme__renamed__make_colorscheme_from_cmap
unsigned char __attribute__((malloc))* kahto_make_cmap_from_colorscheme(const unsigned *scheme, int len);
unsigned __attribute__((malloc))* kahto_make_colorscheme_from_cmap(unsigned *dest, const unsigned char *cmap, int n, int without_ends);

static inline struct kahto_axis* kahto_set_range(struct kahto_axis *axis, double min, double max) {
	axis->min = min;
	axis->max = max;
	axis->range_isset = kahto_range_isset;
	return axis;
}
static inline struct kahto_axis* kahto_set_min(struct kahto_axis *axis, double min) {
	axis->min = min;
	axis->range_isset |= kahto_minbit;
	return axis;
}
static inline struct kahto_axis* kahto_set_max(struct kahto_axis *axis, double max) {
	axis->max = max;
	axis->range_isset |= kahto_maxbit;
	return axis;
}
void kahto_same_range(struct kahto_axis **axs, int naxs);
struct kahto_data* kahto_update_datarange(struct kahto_data *data);

/* get latest graph */
static inline struct kahto_graph* kahto_glg(struct kahto_figure *fig) {
	if (fig->ngraph <= 0)
		return NULL;
	return fig->graph[fig->ngraph-1];
}

/* get latest xaxis */
static inline struct kahto_axis* kahto_glx(struct kahto_figure *fig) {
	for (int i=fig->ngraph-1; i>=0; i--)
		if (fig->graph[i]->yxaxis[1])
			return fig->graph[i]->yxaxis[1];
	return NULL;
}

/* get latest yaxis */
static inline struct kahto_axis* kahto_gly(struct kahto_figure *fig) {
	for (int i=fig->ngraph-1; i>=0; i--)
		if (fig->graph[i]->yxaxis[0])
			return fig->graph[i]->yxaxis[0];
	return NULL;
}

void kahto_init_ticker_default(struct kahto_ticks *this, double min, double max);
void kahto_init_ticker_simple(struct kahto_ticks *this, double min, double max);
void kahto_init_ticker_datetime(struct kahto_ticks *this, double min, double max);
void kahto_init_ticker_arbitrary_datacoord(struct kahto_ticks *this, double min, double max);
void kahto_init_ticker_arbitrary_datacoord_enum(struct kahto_ticks *this, double min, double max);
void kahto_init_ticker_arbitrary_relcoord(struct kahto_ticks *this, double min, double max);
// Don't set this manually. Set axis->logscale=true instead:
void kahto_init_ticker_log(struct kahto_ticks *this, double min, double max);

void kahto_grid_halfway_on_arbitrary(struct kahto_axis *ax); // can be used with arbitrary_datacoord_enum

struct kahto_async {
	struct kahto_figure *figure;
	uint32_t *canvas;
	int ystride;
	unsigned sleeptime_locked_microsec;
	pthread_t _thread;
	signed char volatile _lock, _exit;
	float _fps;
};
int kahto_async_lock(struct kahto_async *async, unsigned wait_sleeptime_microsec);
void kahto_async_unlock(struct kahto_async *async);
void kahto_async_unlock_step(struct kahto_async *async);
void kahto_async_destroy(struct kahto_async *async);
int kahto_async_running(struct kahto_async *async);
void kahto_async_stop(struct kahto_async *async); // destroy without stop is enough
/* waits for all n threads to terminate and destroys them */
void kahto_async_join(struct kahto_async **async, int n);

/* To be used if figure is resized after the layout function is called (included in kahto_show, etc.)
   Earlier fig->wh can be adjusted straightly. */
struct kahto_figure* kahto_set_wh(struct kahto_figure *fig, int width, int height);

void kahto_draw_figure(struct kahto_figure *figure, uint32_t *canvas, int ystride);
void kahto_make_range(struct kahto_figure *);
/* Figure is re-initialized as in kahto_figure_new(), except that ttra is preserved.
   This increases performance because initializing ttra is slow. */
struct kahto_figure* kahto_clean(struct kahto_figure*);

/* These are used automatically when necessary
   but user might need these in user-defined drawing functions, e.g. figure->update. */
int  kahto_topixels(float size, struct kahto_figure *figure) __attribute__((pure));
void kahto_xywh_to_figure(struct kahto_figure*);
void kahto_draw_figures(struct kahto_figure *figure, uint32_t *canvas, int ystride);
void kahto_layout(struct kahto_figure *figure);
void kahto_set_colors(struct kahto_figure*);
void kahto_legend_draw(struct kahto_figure*, uint32_t *canvas, int ystride);
void kahto_draw_graph(struct kahto_graph *graph, uint32_t *canvas, int ystride, struct kahto_figure *fig, long start);
void kahto_clear_data(struct kahto_figure *figure, uint32_t *canvas, int ystride);
void kahto_draw_grid(struct kahto_figure *figure, uint32_t *canvas, int ystride);
void kahto_draw(struct kahto_figure *fig, uint32_t *canvas, int ystride);
void kahto_fill_triangle(uint32_t *canvas, int ystride, const float *xycorners, uint32_t color, const int *xyminmax);

/* Conversion from datacoordinates to pixelcoordinates in the figure.
   Can be useful when custom-drawing things with the kahto_figure.after_drawing function. */
struct kahto_get_datapx {
	double yxmultiplier[2], yxmin[2], yxdiff[2], yxlen[2];
	float (*get_yxpx[2])(const void *vdata, long ind, double axismin, double axisdiff, int axislen, double mul);
	float (*get_epx[2])(const void *vdata, long ind, double axismin, double axisdiff, int axislen, double mul);
};
void kahto_init_get_datapx(struct kahto_get_datapx *out, struct kahto_graph *graph);
int kahto_get_datapx_y(struct kahto_get_datapx get, const void *data, long ind);
int kahto_get_datapx_x(struct kahto_get_datapx get, const void *data, long ind);
int kahto_get_datapx_e(struct kahto_get_datapx get, int which_e, const void *data, long ind);
float kahto_get_fdatapx_y(struct kahto_get_datapx get, const void *data, long ind);
float kahto_get_fdatapx_x(struct kahto_get_datapx get, const void *data, long ind);
float kahto_get_fdatapx_e(struct kahto_get_datapx get, int which_e, const void *data, long ind);

float __attribute__((malloc))* kahto_f4arr(int n, double terminator, ...);

#ifndef KAHTO_NO_VERSION_CHECK
static void __attribute__((constructor)) kahto_check_version() {
	if (__kahto_version_in_library != __kahto_version_in_program)
		goto fail;
	return;
fail: __attribute__((cold));
	  /* Using assembly here to avoid including stdio or unistd in this header. */
	  const char errmsg[] = "The program has to be recompiled (" __FILE__ ").\n";
	  asm (
		  "movq $2, %%rdi\n" // stderr
		  "movq %0, %%rsi\n"
		  "movq %1, %%rdx\n"
		  "movq $1, %%rax\n" // write
		  "syscall\n"
		  :
		  : "rm"(errmsg), "rm"(sizeof(errmsg)-1)
		  : "rdi", "rsi", "rdx", "rax"
	  );
	  asm (
		  "movq $45, %rdi\n" // exit status
		  "movq $60, %rax\n" // exit
		  "syscall\n"
	  );
}
#endif

#endif
