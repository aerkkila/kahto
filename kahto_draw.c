static inline void tocanvas(uint32_t *ptr, int value, uint32_t color) {
	if (!value)
		return;
	int eulav = 255 - value;
	int fg2 = color >> 16 & 0xff,
		fg1 = color >> 8 & 0xff,
		fg0 = color >> 0 & 0xff,
		bg2 = *ptr >> 16 & 0xff,
		bg1 = *ptr >> 8 & 0xff,
		bg0 = *ptr >> 0 & 0xff;
	int c2 = (fg2 * value + bg2 * eulav) / 255,
		c1 = (fg1 * value + bg1 * eulav) / 255,
		c0 = (fg0 * value + bg0 * eulav) / 255;
	*ptr = (color & 0xff<<24) | c2 << 16 | c1 << 8 | c0 << 0;
}

static inline uint32_t from_cmap(const unsigned char *ptr) {
	return
		(ptr[0] << 16 ) |
		(ptr[1] << 8 ) |
		(ptr[2] << 0) |
		(0xff << 24);
}

int kahto_get_idatapx_y(struct kahto_get_datapx get, const void *data, long ind) {
	return iround(get.get_yxpx[0](data, ind, get.yxmin[0], get.yxdiff[0], get.yxlen[0], get.yxmultiplier[0]));
}
int kahto_get_idatapx_x(struct kahto_get_datapx get, const void *data, long ind) {
	return iround(get.get_yxpx[1](data, ind, get.yxmin[1], get.yxdiff[1], get.yxlen[1], get.yxmultiplier[1]));
}
int kahto_get_idatapx_e(struct kahto_get_datapx get, int which_e, const void *data, long ind) {
	return iround(get.get_epx[which_e](data, ind, get.yxmin[0], get.yxdiff[0], get.yxlen[0], get.yxmultiplier[0]));
}
float kahto_get_fdatapx_y(struct kahto_get_datapx get, const void *data, long ind) {
	return get.get_yxpx[0](data, ind, get.yxmin[0], get.yxdiff[0], get.yxlen[0], get.yxmultiplier[0]);
}
float kahto_get_fdatapx_x(struct kahto_get_datapx get, const void *data, long ind) {
	return get.get_yxpx[1](data, ind, get.yxmin[1], get.yxdiff[1], get.yxlen[1], get.yxmultiplier[1]);
}
float kahto_get_fdatapx_e(struct kahto_get_datapx get, int which_e, const void *data, long ind) {
	return get.get_epx[which_e](data, ind, get.yxmin[0], get.yxdiff[0], get.yxlen[0], get.yxmultiplier[0]);
}

void kahto_fill_box(uint32_t *canvas, int ystride, const int *restrict area, uint32_t color);
void kahto_fill_box_safe(uint32_t *canvas, int ystride, const int *restrict area, uint32_t color, const int *maxarea);

void kahto_init_get_datapx(struct kahto_get_datapx *out, struct kahto_graph *graph) {
	int yxlogscale[] = {graph->yxaxis[0]->logscale, graph->yxaxis[1]->logscale};
	struct kahto_data
		*xdata = graph->data.list.xdata,
		*ydata = graph->data.list.ydata;

	*out = (struct kahto_get_datapx) {
		.yxmultiplier = {1, 1},
		.yxmin = { graph->yxaxis[0]->min, graph->yxaxis[1]->min, },
		.get_yxpx = { get_datapx_inv[ydata->type], get_datapx[xdata->type], },
	};
	out->yxdiff[0] = graph->yxaxis[0]->max - out->yxmin[0];
	out->yxdiff[1] = graph->yxaxis[1]->max - out->yxmin[1];

	for (int iyx=0; iyx<2; iyx++)
		if (yxlogscale[iyx]) {
			// convert from log_e to log_base
			out->yxmultiplier[iyx] = 1 / log(graph->yxaxis[iyx]->ticks->tickerdata.log.base);
			if (iyx == 0)
				out->get_yxpx[0] = get_datapx_log_inv[ydata->type];
			else
				out->get_yxpx[1] = get_datapx_log[xdata->type];
			out->yxmin[iyx] = log(out->yxmin[iyx]) * out->yxmultiplier[iyx];
			out->yxdiff[iyx] = log(graph->yxaxis[iyx]->max) * out->yxmultiplier[iyx] - out->yxmin[iyx];
		}


	struct kahto_data *edatalist[] = { graph->data.list.e0data, graph->data.list.e1data, };
	for (int iedata=0; iedata<arrlen(edatalist); iedata++) {
		struct kahto_data *edata = edatalist[iedata];
		if (edata)
			out->get_epx[iedata] =
				yxlogscale[0] ? get_datapx_log_inv[edata->type] :
				get_datapx_inv[edata->type];
	}

	for (int i=0; i<2; i++)
		out->yxlen[i] = graph->yxaxis[i]->ro_minmaxpos[1] - graph->yxaxis[i]->ro_minmaxpos[0] + 1;
}

#include "kahto_draw_multiline.c"
#include "kahto_draw_triangle.c"
#include "kahto_draw_line_experimental.c"
#include "kahto_draw_line_more.c" // other methods
#include "kahto_draw_graph.c"

void kahto_fill_box_safe(uint32_t *canvas, int ystride, const int *restrict area, uint32_t color, const int *maxarea) {
	int j0 = max(maxarea[1], area[1]),
		j1 = min(maxarea[3], area[3]),
		i0 = max(maxarea[0], area[0]),
		i1 = min(maxarea[2], area[2]);
	for (int j=j0; j<j1; j++)
		for (int i=i0; i<i1; i++)
			canvas[j*ystride+i] = color;
}

void kahto_fill_box(uint32_t *canvas, int ystride, const int *restrict area, uint32_t color) {
	for (int j=area[1]; j<area[3]; j++)
		for (int i=area[0]; i<area[2]; i++)
			canvas[j*ystride+i] = color;
}

void kahto_fill_box_xywh(uint32_t *canvas, int ystride, int *xywh, uint32_t color) {
	int area[] = xywh_to_area(xywh);
	kahto_fill_box(canvas, ystride, area, color);
}

void kahto_draw_box(uint32_t *canvas, int ystride, struct kahto_figure *fig, int *area, struct kahto_linestyle *linestyle) {
	int linewidth = topixels(linestyle->thickness, fig);
	if (linewidth == 0 && linestyle->thickness > 0)
		linewidth = 1;
	struct kahto_linestyle lstyle = *linestyle;
	{
		int xy[] = {area[0], area[1], area[0], area[3]};
		for (int i=0; i<linewidth; i++) {
			draw_line(canvas, ystride, xy, area, &lstyle, fig, 0);
			xy[0]++; xy[2]++;
		}
	} {
		int x1 = area[2] - linewidth;
		int xy[] = {x1, area[1], x1, area[3]};
		for (int i=0; i<linewidth; i++) {
			draw_line(canvas, ystride, xy, area, &lstyle, fig, 0);
			xy[0]++; xy[2]++;
		}
	} {
		int xy[] = {area[0], area[1], area[2], area[1]};
		for (int i=0; i<linewidth; i++) {
			draw_line(canvas, ystride, xy, area, &lstyle, fig, 0);
			xy[1]++; xy[3]++;
		}
	} {
		int y1 = area[3] - linewidth;
		int xy[] = {area[0], y1, area[2], y1};
		for (int i=0; i<linewidth; i++) {
			draw_line(canvas, ystride, xy, area, &lstyle, fig, 0);
			xy[1]++; xy[3]++;
		}
	}
}

void kahto_draw_box_xywh(uint32_t *canvas, int ystride, struct kahto_figure *fig, int *xywh, struct kahto_linestyle *linestyle) {
	int area[] = xywh_to_area(xywh);
	kahto_draw_box(canvas, ystride, fig, area, linestyle);
}

static void legend_draw_marker(struct kahto_figure *fig, struct kahto_graph *graph,
	uint32_t *canvas, int ystride, int x0, int y0, int igraph, int borderwidth)
{
	int *xywh = graph->figure->ro_inner_xywh;
	int text_left = fig->legend.ro_text_left;
	int rowheight = topixels(fig->legend.rowheight, fig);

	if (fig->legend.coloronly || graph->legend_coloronly) {
		int xypixels[] = {
			fig->legend.ro_xywh[0] + borderwidth + 1,
			fig->legend.ro_datay[igraph] + fig->legend.ro_xywh[1],
			0,
			fig->legend.ro_datay[igraph+1] + fig->legend.ro_xywh[1],
		};
		kahto_fill_u4(canvas + xypixels[1]*ystride + xypixels[0], graph->color,
			text_left-rowheight*0.3, xypixels[3]-xypixels[1], ystride);
		return;
	}

	int width, height, marker;
	width = height = topixels(graph->markerstyle.size, fig);
	unsigned char bmap_buff[width*height];
	unsigned char *bmap = kahto_data_marker_bmap(graph, bmap_buff, &marker, &width, &height);

	if (graph->linestyle.style) {
		int xypixels[] = {fig->legend.ro_xywh[0]+borderwidth+1, y0, fig->legend.ro_xywh[0]+text_left-rowheight*0.3, y0};
		xypixels[1] += xywh[1];
		xypixels[3] += xywh[1];
		int area[] = xywh_to_area(fig->ro_inner_xywh);
		draw_line(canvas, ystride, xypixels, area, &graph->linestyle, fig, 0);
	}

	struct kahto_axis *caxis = graph->yxaxis[2];
	if (marker) {
		int yx[3] = {y0, x0};
		struct kahto_draw_data_args args = {
			.yxz = yx,
			.canvas = canvas,
			.ystride = ystride,
			.xywh_limits = xywh,
			.bmap = bmap,
			.mapw = width,
			.maph = height,
			.color = graph->color,
			.cmap = caxis ? caxis->cmap : NULL,
			.reverse_cmap = caxis ? caxis->reverse_cmap : 0,
			.alpha = graph->alpha,
		};
		if (graph->data.list.zdata)
			draw_data_xyc(&args);
		else
			draw_datum(&args);
	}

	if (bmap != bmap_buff)
		free(bmap);
}

/* These are called after calling the correct layout functions, which decide where to draw the objects. */

void kahto_draw_ticks(struct kahto_ticks *ticks, unsigned *canvas, int figurewidth, int figureheight, int ystride) {
	char tickbuff[128];
	char *tick = tickbuff;
	struct ttra *ttra = NULL;
	struct kahto_figure *figure = ticks->axis->figure;

	if (ticks->visible_labels && ticks->visible) {
		ttra = figure->ttra;
		ttra->canvas = canvas;
		ttra->ystride = ystride;
		ttra->x1 = figurewidth;
		ttra->y1 = figureheight;
		unsigned mem = ttra->fg_default;
		ttra->fg_default = ticks->color;
		ttra_print(ttra, "\033[0m");
		set_fontheight(figure, ticks->rowheight);
		ttra->fg_default = mem;
	}

	int iort = ticks->axis->direction == 'x';
	int isx = iort;
	int line_px[4];
	line_px[iort+0] = ticks->ro_lines[0];
	line_px[iort+2] = ticks->ro_lines[1];
	int nticks = ticks->tickerdata.common.nticks;
	int gridline[4], *xywh_frame=ticks->axis->figure->ro_inner_xywh;
	int startpos = ticks->axis->ro_minmaxpos[0];
	float px_len_minus_1 = ticks->axis->ro_minmaxpos[1] - startpos; // will be multiplied with float
	gridline[iort] = xywh_frame[iort];
	gridline[iort+2] = xywh_frame[iort] + xywh_frame[iort+2];
	int inner_area[] = xywh_to_area(xywh_frame);
	int side = ticks->axis->pos >= 0.5;

	const double axisdatamin = ticks->axis->min;
	const double axisdatalen = ticks->axis->max - axisdatamin;
	int tot_area[] = {0, 0, ticks->axis->figure->wh[0], ticks->axis->figure->wh[1]};
	tot_area[!iort] = ticks->axis->ro_area[!iort];
	tot_area[!iort+2] = ticks->axis->ro_area[!iort+2];
	int visible_labels = ttra && ticks->visible && ticks->visible_labels;
	for (int itick=0; itick<nticks; itick++) {
		double pos_data = ticks->get_tick(ticks, itick, &tick, 128);
		float pos_rel = (pos_data - axisdatamin) / axisdatalen;
		if (!isx)
			pos_rel = 1 - pos_rel;
		line_px[!iort] = line_px[!iort+2] = startpos + iround(pos_rel * px_len_minus_1);
		if (ticks->visible && ticks->length)
			draw_line(canvas, ystride, line_px, tot_area, &ticks->linestyle, figure, 0);
		int area_text[4] = {0};
		if (tick[0] && visible_labels)
			put_text(ttra, tick, line_px[side*2], line_px[1+side*2], ticks->xyalign_text[0], ticks->xyalign_text[1], ticks->rotation_grad, area_text, 0);
		if (ticks->gridstyle.style) {
			gridline[!iort] = gridline[!iort+2] = line_px[!iort];
			draw_line(canvas, ystride, gridline, inner_area, &ticks->gridstyle, figure, 0);
		}
	}

	if (ticks->get_maxn_subticks) {
		nticks = ticks->get_maxn_subticks(ticks);
		float posdata[nticks];
		nticks = ticks->get_subticks(ticks, posdata);
		line_px[iort+0] = ticks->ro_lines1[0];
		line_px[iort+2] = ticks->ro_lines1[1];
		for (int i=0; i<nticks; i++) {
			float pos_rel = (posdata[i] - axisdatamin) / axisdatalen;
			if (!isx)
				pos_rel = 1 - pos_rel;
			line_px[!iort] = line_px[!iort+2] = startpos + iroundpos(pos_rel * px_len_minus_1);
			if (ticks->visible && ticks->length1)
				draw_line(canvas, ystride, line_px, tot_area, &ticks->linestyle1, figure, 0);
			if (ticks->gridstyle1.style) {
				gridline[!iort] = gridline[!iort+2] = line_px[!iort];
				draw_line(canvas, ystride, gridline, inner_area, &ticks->gridstyle1, figure, 0);
			}
		}
	}
}

void kahto_draw_axistext(struct kahto_axistext *axistext, unsigned *canvas, int figw, int figh, int ystride) {
	struct ttra *ttra = axistext->axis->figure->ttra;
	ttra->canvas = canvas;
	ttra->ystride = ystride;
	ttra->x1 = figw;
	ttra->y1 = figh;
	unsigned mem = ttra->fg_default;
	ttra->fg_default = axistext->axis->linestyle.color;
	ttra_print(ttra, "\033[0m");
	set_fontheight(axistext->axis->figure, axistext->rowheight);
	int *area = axistext->ro_area;
	put_text(ttra, axistext->text.c, area[0], area[1], 0, 0, axistext->rotation_grad, area, 0);
	ttra->fg_default = mem;
}

void _draw_coloraxis(struct kahto_axis *axis, unsigned *canvas, int figurewidth, int figureheight, int ystride) {
	const unsigned char *cmap = axis->cmap;
	int isx = axis->direction == 'x';
	int len = axis->ro_area[2+!isx] - axis->ro_area[0+!isx];
	int len1 = axis->ro_area[2+isx] - axis->ro_area[0+isx];
	unsigned char levels[len];
	{
		double centerfrac = (axis->center - axis->min) / (axis->max - axis->min);
		double limits[] = {0, len*centerfrac, len};
		typeof(get_datalevel_u2) *getlevel = my_isnan(axis->center) ?
			get_datalevel_u2 : get_datalevel_with_center_u2;
		if (!isx) // y-axis goes from bottom to top
			for (int i=0; i<len; i++) {
				unsigned short value = len-1-i;
				levels[i] = getlevel(&value, 0, limits, 255);
			}
		else
			for (unsigned short i=0; i<len; i++)
				levels[i] = getlevel(&i, 0, limits, 255);
	}

	if (axis->reverse_cmap)
		for (int i=0; i<len; i++)
			levels[i] = 255 - levels[i];
	uint32_t (*canvas1)[ystride] = (void*)(canvas + axis->ro_area[1]*ystride + axis->ro_area[0]);
	if (!isx)
		for (int j=0; j<len; j++) {
			unsigned color = from_cmap(cmap + levels[j] * 3);
			for (int i=0; i<len1; i++)
				canvas1[j][i] = color;
		}
	else {
		for (int i=0; i<len; i++)
			canvas1[0][i] = from_cmap(cmap + levels[i] * 3);
		for (int j=1; j<len1; j++)
			memcpy(canvas1[j], canvas1[0], sizeof(canvas1[0]));
	}
}

void kahto_draw_axis(struct kahto_axis *axis, unsigned *canvas, int figurewidth, int figureheight, int ystride) {
	if (!axis || axis->direction < 0 || axis->visible <= 0 ||
		my_isnan(axis->min) || my_isnan(axis->max)
	)
		return;
	int isx = axis->direction == 'x';

	if (axis->cmap)
		_draw_coloraxis(axis, canvas, figurewidth, figureheight, ystride);

	if (axis->linestyle.style != kahto_line_none_e) {
		typeof(axis->ro_area[0]) area[4];
		memcpy(area, axis->ro_area, sizeof(area));
		if (area[isx] < 0) area[isx] = 0;
		if (area[isx+2] > axis->figure->wh[isx])
			area[isx+2] = axis->figure->wh[isx];

		int WH[] = {figurewidth, figureheight};
		if (area[isx+2] > WH[isx]) area[isx+2] = WH[isx];

		if (axis->linestyle.style)
			kahto_fill_box(canvas, ystride, area, axis->linestyle.color);
	}

	if (axis->ticks)
		kahto_draw_ticks(axis->ticks, canvas, figurewidth, figureheight, ystride);

	for (int i=0; i<axis->ntexts; i++)
		kahto_draw_axistext(axis->text[i], canvas, figurewidth, figureheight, ystride);
}

void kahto_draw_legend(struct kahto_figure *fig, uint32_t *canvas, int ystride) {
	if (!fig->legend.visible || fig->legend.ro_cannot_draw==1 ||
		(fig->legend.visible < 0 && fig->legend.ro_cannot_draw==3))
		return;
	uint32_t fillcolor = fig->background;
	switch (fig->legend.fill) {
		case kahto_fill_color_e:
			fillcolor = fig->legend.fillcolor;
			/* run through */
		case kahto_fill_bg_e:
			kahto_fill_box_xywh(canvas, ystride, fig->legend.ro_xywh, fillcolor);
			/* run through */
		case kahto_no_fill_e:
			kahto_draw_box_xywh(canvas, ystride, fig, fig->legend.ro_xywh, &fig->legend.borderstyle);
			break;
	}

	int leg_x0 = fig->legend.ro_xywh[0];
	int leg_y0 = fig->legend.ro_xywh[1];
	int linewidth = topixels(fig->legend.borderstyle.thickness, fig);
	/* +1 to y to leave empty space between the letter and the borderline */
	ttra_set_xy0(fig->ttra, leg_x0 + fig->legend.ro_text_left + linewidth, leg_y0 + linewidth + 1);
	for (int i=0; i<fig->ngraph; i++) {
		if (!fig->graph[i]->label)
			continue;
		legend_draw_marker(
			fig, fig->graph[i], canvas, ystride,
			leg_x0 + fig->legend.ro_text_left/2,
			fig->legend.ro_xywh[1] + (fig->legend.ro_datay[i] + fig->legend.ro_datay[i+1]) / 2 + linewidth + 1,
			i, linewidth);
		/* drawing a literal marker changes fontheight */
		if (fig->graph[i]->label) {
			set_fontheight(fig, fig->legend.rowheight);
			uint32_t mem = fig->ttra->bg_default;
			fig->ttra->bg_default = fillcolor;
			ttra_printf(fig->ttra, "\033[0m%s\n", fig->graph[i]->label);
			fig->ttra->bg_default = mem;
		}
	}
}

void kahto_draw_figure(struct kahto_figure *figure, uint32_t *canvas, int ystride) {
	if (figure->background)
		kahto_fill_u4(canvas, figure->background, figure->wh[0], figure->wh[1], ystride);
	if (figure->ro_cannot_draw)
		return;
	if (!figure->ro_colors_set)
		kahto_set_colors(figure);

	struct ttra *ttra = figure->ttra;
	ttra->canvas = canvas;
	ttra->ystride = ystride;
	ttra->x1 = figure->wh[0];
	ttra->y1 = figure->wh[1];
	ttra_printf(ttra, "\e[0m");

	for (int i=0; i<figure->naxis; i++)
		kahto_draw_axis(figure->axis[i], canvas, figure->wh[0], figure->wh[1], ystride);

	/* Draw graphes using the right zorder. */
	int znext = (unsigned)-1 >> 1; // int max
	for (int i=0; i<figure->ngraph; i++)
		update_min(znext, figure->graph[i]->zorder);
	while (1) {
		int znow = znext;
		znext = (unsigned)-1 >> 1;
		for (int i=0; i<figure->ngraph; i++) {
			struct kahto_graph *g = figure->graph[i];
			if (g->zorder == znow)
				kahto_draw_graph(g, canvas, ystride, figure, 0);
			else if (g->zorder > znow && g->zorder < znext)
				znext = g->zorder;
		}
		if (znext == znow)
			break;
	}

	kahto_draw_legend(figure, canvas, ystride);

	if (figure->title.text) {
		struct kahto_text *text = &figure->title;
		set_fontheight(figure, text->rowheight);
		put_text(ttra, text->text, text->ro_area[0], text->ro_area[1], 0, 0, text->rotation_grad, text->ro_area, 0);
	}
	for (int i=0; i<figure->ntexts; i++) {
		struct kahto_text *text = figure->texts+i;
		set_fontheight(figure, text->rowheight);
		put_text(ttra, text->text, text->ro_area[0], text->ro_area[1], 0, 0, text->rotation_grad, text->ro_area, 0);
	}

	if (figure->after_drawing)
		figure->after_drawing(figure, canvas, ystride);
	++figure->draw_counter;
}

void kahto_draw_figures(struct kahto_figure *fig, uint32_t *canvas, int ystride) {
	kahto_draw_figure(fig, canvas, ystride); // before subfigures to not cover them with background color
	struct kahto_figure *f;
	int zorder_next = (unsigned)-1 >> 1; // int max
	for (int i=0; i<fig->nsubfigures; i++)
		if ((f = fig->subfigures[i]))
			update_min(zorder_next, f->zorder);
	while (1) {
		int zorder_now = zorder_next;
		zorder_next = (unsigned)-1 >> 1;
		for (int i=0; i<fig->nsubfigures; i++)
			if ((f = fig->subfigures[i])) {
				if (f->zorder == zorder_now)
					kahto_draw_figures(f, canvas + f->ro_corner[1]*ystride + f->ro_corner[0], ystride);
				else if (f->zorder > zorder_now && f->zorder < zorder_next)
					zorder_next = f->zorder;
			}
		if (zorder_now == zorder_next)
			break;
	}
	if (fig->revert_fixes)
		fig->revert_fixes(fig);
}

void kahto_draw(struct kahto_figure *fig, uint32_t *canvas, int ystride) {
	kahto_layout(fig);
	kahto_draw_figures(fig, canvas, ystride);
}

/* This is embeded to draw_ticks, but animation may need a standalone function. */
void kahto_draw_grid(struct kahto_figure *figure, uint32_t *canvas, int ystride) {
	int naxis = figure->naxis;
	int *xywh = figure->ro_inner_xywh;
	int inner_area[] = xywh_to_area(xywh);
	for (int iaxis=0; iaxis<naxis; iaxis++) {
		struct kahto_axis *axis = figure->axis[iaxis];
		struct kahto_ticks *ticks = axis->ticks;
		if (!ticks || !ticks->gridstyle.style)
			continue;
		int nticks = ticks->tickerdata.common.nticks;
		int isx = axis->direction == 'x';
		const double axisdatamin = axis->min;
		const double axisdatalen = axis->max - axisdatamin;
		int gridline[4];
		gridline[isx] = xywh[isx];
		gridline[isx+2] = xywh[isx] + xywh[isx+2];
		for (int itick=0; itick<nticks; itick++) {
			double pos_data = ticks->get_tick(ticks, itick, NULL, 0);
			double pos_rel = (pos_data - axisdatamin) / axisdatalen;
			if (!isx)
				pos_rel = 1 - pos_rel;
			gridline[!isx] = gridline[!isx+2] = xywh[!isx] + iroundpos(pos_rel * xywh[!isx+2]);
			draw_line(canvas, ystride, gridline, inner_area, &ticks->gridstyle, figure, 0);
		}
	}
}
