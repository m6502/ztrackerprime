#ifndef ZT_PATTERNDISPLAY_INCLUDED_
#define ZT_PATTERNDISPLAY_INCLUDED_

#include "lc_sdl_wrapper.h"
#include "UserInterface.h"

class Frame;
class Drawable ;

class PatternDisplay : public UserInterfaceElement
{
    public:

        Frame *frame;
        int disp_row;
        // Last position actually painted, retained while playback is stopped.
        int disp_pattern, disp_order, disp_playmode, disp_song_generation;
        int cur_pat_view;
        int starttrack;
        int tracks,tracksize;
        int clear;

        int cur_track;


        PatternDisplay();
        ~PatternDisplay();

        int update();
        int mouseupdate(int cur_element);
        void draw(Drawable *S, int active);

        void disp_playing_row(int x,int y, int pattern, int row, Drawable *S, TColor bg);
        void update_frame(void);
        void disp_playing_pattern(Drawable *S);
        char* printNote(char *str, event *r);
        void disp_track_headers(Drawable *S);
};

#endif
