static float _multiline_get_alpha(float radius, float *dmem) {
	float d = fabs(dmem[0]);
	float d1 = dmem[1];
	float d2 = dmem[2];
	update_min(d1, d2);
	float alpha = 1 + radius - d; // 1 - (d-radius)
	float alpha1 = d1 + 0.5;
	if (alpha < 0 || alpha1 < 0)
		return 0;
	update_min(alpha, 1);
	update_min(alpha1, 1);
	alpha *= alpha1; // xy + x(1-y) = x(y+1-y) = x: two lines are combined correctly
	return alpha;
}

static float multiline_get_alpha(const float *params, const float (*normals)[3], float radius, float *dmem, int x, int y) {
	dmem[0] = params[0]*y + params[1]*x + params[2];
	dmem[1] = normals[0][0]*y + normals[0][1]*x + normals[0][2];
	dmem[2] = normals[1][0]*y + normals[1][1]*x + normals[1][2];
	return _multiline_get_alpha(radius, dmem);
}

static float multiline_get_alpha_nextx(const float *params, const float (*normals)[3], float radius, float *dmem) {
	dmem[0] += params[1];
	dmem[1] += normals[0][1];
	dmem[2] += normals[1][1];
	return _multiline_get_alpha(radius, dmem);
}

static float multiline_get_alpha_prevx(const float *params, const float (*normals)[3], float radius, float *dmem) {
	dmem[0] -= params[1];
	dmem[1] -= normals[0][1];
	dmem[2] -= normals[1][1];
	return _multiline_get_alpha(radius, dmem);
}

static float multiline_get_alpha_nexty(const float *params, const float (*normals)[3], float radius, float *dmem) {
	dmem[0] += params[0];
	dmem[1] += normals[0][0];
	dmem[2] += normals[1][0];
	return _multiline_get_alpha(radius, dmem);
}

static float multiline_get_alpha_jumpx(const float *params, const float (*normals)[3], float radius, float *dmem, float jump) {
	dmem[0] += jump * params[1];
	dmem[1] += jump * normals[0][1];
	dmem[2] += jump * normals[1][1];
	return _multiline_get_alpha(radius, dmem);
}

static void multiline_jumpx(const float *params, const float (*normals)[3], float radius, float *dmem, float jump) {
	dmem[0] += jump * params[1];
	dmem[1] += jump * normals[0][1];
	dmem[2] += jump * normals[1][1];
}

void kahto_draw_graph_multiline
(struct kahto_graph *graph, struct kahto_figure *fig, struct kahto_draw_data_args *args) {
	if (!graph->data.list.ydata->length)
		return;
	struct kahto_data
		*xdata = graph->data.list.xdata,
		*ydata = graph->data.list.ydata;

	struct kahto_get_datapx getpx;
	kahto_init_get_datapx(&getpx, graph);
	int area[] = xywh_to_area(fig->ro_inner_xywh);

	int startpos_yx[2];
	for (int i=0; i<2; i++)
		startpos_yx[i] = graph->yxaxis[i]->ro_minmaxpos[0];

	int width = area[2] - area[0];
	int height = area[3] - area[1];
	float (*acanvas_)[width] = calloc(height * sizeof(acanvas_[0]), 1);
	float (*acanvas)[width] = (void*)(acanvas_[-area[1]] - area[0]);
	unsigned (*canvas)[args->ystride] = (void*)args->canvas;
	int (*xlimits_)[2] = malloc(height * sizeof(xlimits_[0]));
	for (int i=0; i<height; i++) {
		xlimits_[i][0] = area[2];
		xlimits_[i][1] = area[0];
	}
	int (*xlimits)[2] = xlimits_ - area[1];

	/* help for xdata */
	double xstep = xdata->length > 1 ? (xdata->minmax[1] - xdata->minmax[0]) / (xdata->length-1) : 0;
	double xpix_per_step = getpx.yxlen[1] / getpx.yxdiff[1] * xstep;
	double x0data_axis = xdata->minmax[0] - getpx.yxmin[1];

	float xoffset = (xdata->data ? 0 :
		get_datapx[kahto_f8](&graph->xoffset, 0, getpx.yxmin[1], getpx.yxdiff[1], getpx.yxlen[1], 1));
	long end = graph->data.list.ydata->length;

	float radius = tofpixels(graph->linestyle.thickness, fig) * 0.5;

	float yx[2][2];
	yx[0][0] = yx[0][1] = yx[1][0] = yx[1][1] = NOT_A_PIXEL;
	int which = 1;
	for (long ipoint=0; ipoint<end; ipoint++) {
		which = !which;
		yx[which][0] = kahto_get_fdatapx_y(getpx, ydata->data, ipoint*ydata->stride);

		if (xdata->data)
			yx[which][1] = kahto_get_fdatapx_x(getpx, xdata->data, ipoint*xdata->stride);
		else
			yx[which][1] = xoffset + (x0data_axis + ipoint*xstep) *  xpix_per_step;

		if (yx[which][0] == NOT_A_PIXEL || yx[which][1] == NOT_A_PIXEL)
			continue;

		yx[which][0] += startpos_yx[0];
		yx[which][1] += startpos_yx[1];

		if (yx[!which][0] == NOT_A_PIXEL || yx[!which][1] == NOT_A_PIXEL)
			continue;

		float params[3]; // line: p0*y + p1*x + p2 = 0
		params[1] = yx[0][0] - yx[1][0];
		params[0] = yx[1][1] - yx[0][1];
		float d = sqrt(params[0]*params[0] + params[1]*params[1]);
		params[0] /= d;
		params[1] /= d;
		params[2] = -(params[0]*yx[which][0] + params[1]*yx[which][1]);

		int minx = yx[1][1] < yx[0][1],
			miny = yx[1][0] < yx[0][0];
		int x0 = ifloor(yx[minx][1] - radius),
			x1 = iceil(yx[!minx][1] + radius) + 1,
			y0 = ifloor(yx[miny][0] - radius),
			y1 = iceil(yx[!miny][0] + radius) + 1;
		update_max(x0, area[0]);
		update_min(x1, area[2]);
		update_max(y0, area[1]);
		update_min(y1, area[3]);
		if (x0 >= x1 || y0 >= y1)
			continue;

		/* Normal lines that show the ends of the drawn line. */
		float normals[2][3];
		for (int iend=0; iend<2; iend++) {
			normals[iend][0] = params[1];
			normals[iend][1] = -params[0];
			normals[iend][2] = -(normals[iend][0]*yx[iend][0] + normals[iend][1]*yx[iend][1]);
			if (normals[iend][0]*yx[!iend][0] + normals[iend][1]*yx[!iend][1] + normals[iend][2] < 0)
				for (int ip=0; ip<3; ip++)
					normals[iend][ip] *= -1; // the other end, and thus the whole line goes to the positive side
		}

		int x = x0, y = y0, xleft, xright;
		float dmem[3], dmem1[3];
		float alpha = multiline_get_alpha(params, normals, radius, dmem, x, y);
		/* find a nonzero alpha */
		while (!alpha) {
			while (x+1 < x1) {
				++x;
				if ((alpha = multiline_get_alpha_nextx(params, normals, radius, dmem)))
					goto found_left;
			}
			if (++y >= y1)
				break;
			if ((alpha = multiline_get_alpha_nexty(params, normals, radius, dmem)))
				goto found_right;

			while (x > x0) {
				--x;
				if ((alpha = multiline_get_alpha_prevx(params, normals, radius, dmem)))
					goto found_right;
			}
			if (++y >= y1)
				break;
			alpha = multiline_get_alpha_nexty(params, normals, radius, dmem);
		}
		if (!alpha)
			continue; // for ipoint < end

found_left:
		memcpy(dmem1, dmem, sizeof(dmem));
		acanvas[y][x] += alpha;

		xleft = xright = x;
		while (xright+1 < x1) {
			++xright;
			if (!(alpha = multiline_get_alpha_nextx(params, normals, radius, dmem1)))
				break;
			acanvas[y][xright] += alpha;
		}

		if (0) {
found_right:
			memcpy(dmem1, dmem, sizeof(dmem));
			acanvas[y][x] += alpha;
			xleft = xright = x;
			while (xleft > x0) {
				--xleft;
				if (!(alpha = multiline_get_alpha_prevx(params, normals, radius, dmem)))
					break;
				acanvas[y][xleft] += alpha;
			}
		}

		update_min(xlimits[y][0], xleft);
		update_max(xlimits[y][1], xright+1);

		while (++y < y1) {
			alpha = multiline_get_alpha_nexty(params, normals, radius, dmem);
			int left_was_nonzero = alpha > 0;
			/* go midwards until alpha > 0 */
			while (!alpha && xleft+1 < xright) {
				++xleft;
				alpha = multiline_get_alpha_nextx(params, normals, radius, dmem);
			}
			acanvas[y][xleft] += alpha;
			int memxleft = xleft; // mark the start of area from left
			/* go midwards until alpha == 1 */
			if (alpha < 1)
				while (xleft+1 < xright) {
					++xleft;
					alpha = multiline_get_alpha_nextx(params, normals, radius, dmem);
					if (alpha >= 1)
						break;
					acanvas[y][xleft] += alpha;
				}
			int there_is_1_between_leftright = alpha >= 1;

			alpha = multiline_get_alpha_nexty(params, normals, radius, dmem1);
			int right_was_nonzero = alpha > 0;
			/* go midwards until alpha > 0 */
			while (!alpha && xright-1 > xleft) {
				--xright;
				alpha = multiline_get_alpha_prevx(params, normals, radius, dmem1);
			}
			if (xright > xleft) // might not be if width == 1
				acanvas[y][xright] += alpha;
			int memxright = xright; // mark the start of area from right
			/* go midwards until alpha == 1 */
			if (alpha < 1) {
				if (there_is_1_between_leftright)
					while (1) {
						--xright;
						alpha = multiline_get_alpha_prevx(params, normals, radius, dmem1);
						if (alpha >= 1)
							break;
						if (xright <= xleft)
							asm ("int $3");
						acanvas[y][xright] += alpha;
					}
				else
					while (xright-1 > xleft) {
						acanvas[y][xright] += multiline_get_alpha_prevx(params, normals, radius, dmem1);
						--xright;
					}
			}

			if (there_is_1_between_leftright)
				for (int x=xleft; x<=xright; x++)
					acanvas[y][x] = 1;

			if (left_was_nonzero && memxleft > x0) {
				alpha = multiline_get_alpha_jumpx(params, normals, radius, dmem, memxleft-1 - xleft);
				xleft = memxleft-1;
				while (alpha > 0) {
					acanvas[y][xleft] += alpha;
					if (xleft <= x0)
						break;
					--xleft;
					alpha = multiline_get_alpha_prevx(params, normals, radius, dmem);
				}
			}
			else {
				multiline_jumpx(params, normals, radius, dmem, memxleft - xleft);
				xleft = memxleft;
			}
			update_min(xlimits[y][0], xleft);

			if (right_was_nonzero && memxright < x1-1) {
				alpha = multiline_get_alpha_jumpx(params, normals, radius, dmem1, memxright+1 - xright);
				xright = memxright+1;
				while (alpha > 0) {
					acanvas[y][xright] += alpha;
					if (xright >= x1-1)
						break;
					++xright;
					alpha = multiline_get_alpha_nextx(params, normals, radius, dmem1);
				}
			}
			else {
				multiline_jumpx(params, normals, radius, dmem1, memxright - xright);
				xright = memxright;
			}
			update_max(xlimits[y][1], xright+1);

		} // while y < y1
	} // for ipoint in graph

	/* put color to canvas using the alpha values */
	for (int i=area[1]; i<area[3]; i++) {
		int end = xlimits[i][1];
		int ii = xlimits[i][0];
		float zero[4] = {0};
		goto in;
		for (; ii<end-4; ii+=4) {
			if (!memcmp(acanvas[i]+ii, zero, sizeof(zero)))
				continue;
in:
			for (int iii=0; iii<4; iii++) {
				float a = min(acanvas[i][ii+iii], 1);
				tocanvasf(canvas[i]+ii+iii, a, args->color);
			}
		}
		for (; ii<end; ii++) {
			float a = min(acanvas[i][ii], 1);
			tocanvasf(canvas[i]+ii, a, args->color);
		}
	}

	free(acanvas_);
	free(xlimits_);
}
