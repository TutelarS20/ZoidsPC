#ifndef PORT_MASK_TUNER_H
#define PORT_MASK_TUNER_H
/* Mask tuner: hand-tune a model's lens/emissive UV trapezoid against the
   original atlas and the live workshop preview. Lens overrides go through
   port/src/lens.c (masks.ini next to paint.ini). */
typedef void (*MaskTunerLensCallback)(int enabled, const float rgb[3]);

/* Draw the panel inside the paint workshop. model is the selected archive
   stem (b02, a08, ...); lens sends the enable/colour change to the workshop
   command queue and may be NULL. */
void mask_tuner_draw(const char *model, MaskTunerLensCallback lens);

/* Standalone section for the F3 debug menu (model comes from a text field). */
void mask_tuner_debug_draw(void);

/* Expand and focus the panel the next time it is drawn (F7). */
void mask_tuner_focus(void);

#endif
