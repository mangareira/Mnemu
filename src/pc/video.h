#ifndef PC_VIDEO_H
#define PC_VIDEO_H

int video_init(void);
void video_clear(void);
void video_on_band(const unsigned char *indices, unsigned int first_line, unsigned int lines);
void video_present(void);
void video_shutdown(void);

#endif
