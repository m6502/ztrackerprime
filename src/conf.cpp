/*************************************************************************
 *
 * FILE  conf.cpp
 * $Id: conf.cpp,v 1.25 2002/04/12 17:16:55 zonaj Exp $
 *
 * DESCRIPTION 
 *   .conf file loading class.
 *
 * This file is part of ztracker - a tracker-style MIDI sequencer.
 *
 * Copyright (c) 2000-2001, Christopher Micali <micali@concentric.net>
 * Copyright (c) 2001, Daniel Kahlin <tlr@users.sourceforge.net>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the names of the copyright holders nor the names of their
 *    contributors may be used to endorse or promote products derived 
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * ``AS IS´´ AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 ******/

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

#include <SDL.h>

#include "conf.h"
#include "keybindings.h"
#include "midi_mappings.h"

#include "zt.h"

#include <filesystem>
#include <string>

// cur_dir is captured before browsing or applying the default song directory.
static std::string configuration_path()
{
    return (std::filesystem::path(cur_dir ? cur_dir : ".") / "zt.conf").string();
}

bool ZTConf::apply_default_directory(bool only_if_changed)
{
    if (only_if_changed && applied_default_directory == default_directory) return true;
    const std::filesystem::path directory =
        std::filesystem::path(cur_dir ? cur_dir : ".") / default_directory;
    std::error_code error;
    std::filesystem::current_path(directory, error);
    if (error) {
        fprintf(stderr, "zt: cannot use default directory '%s': %s\n",
                directory.string().c_str(), error.message().c_str());
        return false;
    }
    applied_default_directory = default_directory;
    return true;
}

conf::conf() {
    filename = NULL;
    hash = new list;
}
conf::conf(const char *filen) {
    hash = new list;
    filename = NULL;
    load(filen);
}

conf::~conf() {
    if (filename)
        free(filename);
    delete hash;
}

void conf::stripspace(char *buf) {
    int i=0,l,p,o=0;
    l=strlen(buf);
    if (buf[0] != ' ')
        return;
    while(buf[i] == ' ' && buf[i]) i++;
    for(p=i;p<l;p++)
        buf[o++] = buf[p];
    buf[l-i]=0;
}
int conf::load(const char *filen) {
    FILE *fp;
    char buf[512];
    char *p1,*p2,*p3;
    if (filen) {
        if (filename)
            free(filename);
        filename = strdup(filen);
    }
    if (!(fp=fopen(filename,"rt")))
        return 0;
    while(!feof(fp)) {
        fgets(buf,512,fp);
        stripspace(buf);
        if (buf[0] != '#') {
            p1 = p2 = buf;
            while((*p2 != ':') && (*p2 != 0))
                p2++;
            if (*p2 == ':') {
                *p2 = 0;
                p2+=2;
                while(*p2==' ' && *p2)
                    p2++;
                p3=p2;
                while(*p2) {
                    if (*p2 == '\n' || *p2 =='\r')
                        *p2=0;
                    else
                        p2++;
                }
                p2--;
                while(*p2==' ' && p2>p3)
                    p2--;
                p2++; *p2=0;
                hash->insert(p1,p3);
            }
        }
    }
    fclose(fp);
    return -1;
}

/*
int conf::load(istream *is) {
    char buf[512];
    char *p1,*p2,*p3;
    if (!is) return 0;
    while(!is->eof()) {
        
        is->getline((char *)&buf[0],4,'\n');
//      is >> (char *)buf;
        stripspace(buf);
        if (buf[0] != '#') {
            p1 = p2 = buf;
            while((*p2 != ':') && (*p2 != 0))
                p2++;
            if (*p2 == ':') {
                *p2 = 0;
                p2+=2;
                while(*p2==' ' && *p2)
                    p2++;
                p3=p2;
                while(*p2) {
                    if (*p2 == '\n' || *p2 =='\r')
                        *p2=0;
                    else
                        p2++;
                }
                p2--;
                while(*p2==' ' && p2>p3)
                    p2--;
                p2++; *p2=0;
                hash->insert(p1,p3);
            }
        }
    }
    return -1;
}
*/
int conf::hex2dec(char *c) {
    if (c[0] >= 'A' && c[0]<='F')
        return (c[0]-'A'+10);
    else
        return (c[0]-'0');
}
int conf::getcolor(const char *key, int part) { /* 0=r 1=g 2=b */
    int result=0;
    char c[2];
    char *color_data = get(key);
    if (color_data) {
        c[0] = toupper(color_data[(part*2)+1]);
        c[1] = toupper(color_data[(part*2)+2]);
        result = hex2dec(&c[0]) << 4;
        result += hex2dec(&c[1]);
    }
    return result;
}
int conf::save(const char *filen) {
    char *key;
    FILE *fp;
    hash->reset();
    if (filen) {
        if (filename)
            free(filename);
        filename = strdup(filen);
    }
    if (!(fp=fopen(filename,"wt")))
        return 0;
    while((key=hash->getnextkey()))
        fprintf(fp,"%s: %s\n",key,hash->getstrdata(key));
    fclose(fp);
    return 1;
}

char* conf::get(const char *key) {
    return hash->getstrdata(key);
}
void conf::remove(const char *key) {
    hash->remove(key);
}
void conf::set(const char *key, const char *value,int dat) {
    if (hash->remove(key) == -1)
        SDL_Delay(1);
    if (hash->insert(key,value,dat)==-1)
        SDL_Delay(1);
    SDL_Delay(1);
}

ZTConf::ZTConf() {

    // Initialize those global variables
    Config = new conf;//NULL;
    full_screen = 0;
//    do_fade = 1; // fade_in_out ?
    auto_open_midi = 1;
    strcpy(skin, "default");
//    skin[0] = '\0';
    work_directory[0] = '\0';
    midi_in_sync = 0; // flag_midiinsync
    midi_in_sync_chase_tempo = 0; // off by default; requires midi_in_sync
    ableton_link_enable = 0;            // Ableton Link off by default (no surprise LAN traffic)
    ableton_link_start_stop_sync = 1;   // transport (play/stop) sharing on by default; only takes effect once ableton_link_enable is on
    ableton_link_quantum = 4;           // one bar of 4/4
    sync_offset_ms = 0;                 // play this many ms early under external sync
    auto_send_panic = 1; // flag_autosendpanic
    highlight_increment = 8;
    lowlight_increment = 8;

    // <Manu> Por  defecto siempre tamaño 64!! ---------------- [EN: default is always size 64!]

    //    pattern_length = 128;
    pattern_length = 64;

    // --------------------------------------------------------

    key_repeat_time = 30;
    key_wait_time = 250;
    autosave_interval_seconds = 60;
    midi_clock = 1; // default_midiclock;
    midi_stop_start = 1; // default_midistopstart;
    instrument_global_volume = 127;
    playback_highlight_notes = 1;
    cur_edit_mode = VIEW_REGULAR;
    playback_view = PLAYBACK_COMPACT;
    default_tpb = 8;
    default_bpm = 138;
    prebuffer_rows = 8;
    step_editing = 1;
    centered_editing = 1;

    screen_width  = DEFAULT_RESOLUTION_X ;
    screen_height = DEFAULT_RESOLUTION_Y ;
    zoom = 2.0f ;
    strcpy(scale_filter, "linear");

    autoload_ztfile = 0;
    autoload_ztfile_filename[0] = '\0';
    control_navigation_amount = 2;
    default_directory[0] = '\0';
    record_velocity = 1;
    cc_draw_overwrite = 0;  // default OFF: protect existing drawbars
    keyjazz_piano_layout = 0;  // default OFF: classic tracker keyjazz layout
    post_load_page = POST_LOAD_PATTERN_EDIT;
    note_audition_step_mode = ZT_NAS_EDITSTEP;
    ccizer_folder[0] = '\0';
    syx_folder[0]    = '\0';
    ccenv_folder[0]  = '\0';
    syx_recv_max_files = 100;   // ~50 MB at typical 500 KB / patch dump
}

ZTConf::~ZTConf() {
    if (Config)
        delete Config;
}



// ------------------------------------------------------------------------------------------------
//
//
int ZTConf::load() 
{
  char *temp ;
  
  if (!Config->load(configuration_path().c_str())) return -1;

  
  //    colorfile = Config->get("color_file");
  //    strcpy(COLORFILE,colorfile);
  
  temp = Config->get("skin") ;

  if(temp) strcpy(skin,temp) ;

  ////////////////////////////////////////////////
  // here we load some new options
  
  if(Config->get("screen_width"))                     screen_width = atoi(Config->get("screen_width"));
  if(Config->get("screen_height"))                    screen_height = atoi(Config->get("screen_height"));
  if(Config->get("zoom"))                             zoom = atof(Config->get("zoom"));
  if(Config->get("scale_filter")) {
      strncpy(scale_filter, Config->get("scale_filter"), sizeof(scale_filter) - 1);
      scale_filter[sizeof(scale_filter) - 1] = '\0';
  }

  if(screen_width < MINIMUM_SCREEN_WIDTH) screen_width = MINIMUM_SCREEN_WIDTH ;
  if(screen_height < MINIMUM_SCREEN_HEIGHT) screen_height = MINIMUM_SCREEN_HEIGHT ;

  if(Config->get("control_navigation_amount"))        control_navigation_amount = atoi(Config->get("control_navigation_amount"));
  if(Config->get("default_pattern_length"))           pattern_length = atoi(Config->get("default_pattern_length"));
  if(Config->get("default_instrument_global_volume")) instrument_global_volume = atoi(Config->get("default_instrument_global_volume"));
  if(Config->get("default_highlight_increment"))      highlight_increment = atoi(Config->get("default_highlight_increment"));
  if(Config->get("default_lowlight_increment"))       lowlight_increment = atoi(Config->get("default_lowlight_increment"));
  if(Config->get("default_view_mode"))                cur_edit_mode = atoi(Config->get("default_view_mode"));
  if(Config->get("playback_highlight_notes")) playback_highlight_notes = getFlag("playback_highlight_notes");
  if(Config->get("playback_view")) {
      playback_view = atoi(Config->get("playback_view"));
      if (playback_view < PLAYBACK_COMPACT || playback_view > PLAYBACK_VU)
          playback_view = PLAYBACK_COMPACT;
  }
  if(Config->get("post_load_page")) {
      post_load_page = atoi(Config->get("post_load_page"));
      if (post_load_page < 0 || post_load_page >= POST_LOAD_PAGE_COUNT)
          post_load_page = POST_LOAD_PATTERN_EDIT;
  }
  if(Config->get("note_audition_step_mode")) {
      note_audition_step_mode = atoi(Config->get("note_audition_step_mode"));
      if (note_audition_step_mode < ZT_NAS_NONE ||
          note_audition_step_mode > ZT_NAS_EDITSTEP) {
          note_audition_step_mode = ZT_NAS_EDITSTEP;
      }
  }
  temp = Config->get("ccizer_folder");
  if (temp) {
      strncpy(ccizer_folder, temp, MAX_PATH);
      ccizer_folder[MAX_PATH] = '\0';
  }
  temp = Config->get("syx_folder");
  if (temp) {
      strncpy(syx_folder, temp, MAX_PATH);
      syx_folder[MAX_PATH] = '\0';
  }
  if (Config->get("syx_recv_max_files")) {
      syx_recv_max_files = atoi(Config->get("syx_recv_max_files"));
      if (syx_recv_max_files < 0) syx_recv_max_files = 0;
  }
  temp = Config->get("ccenv_folder");
  if (temp) {
      strncpy(ccenv_folder, temp, MAX_PATH);
      ccenv_folder[MAX_PATH] = '\0';
  }
  
  ////////////////////////////////////////////////
  
#ifndef DISABLED_CONFIGURATION_VALUES
  if (Config->get("key_repeat"))                      key_repeat_time = atoi(Config->get("key_repeat"));
  if (Config->get("key_wait"))                        key_wait_time = atoi(Config->get("key_wait"));
#endif
  if (Config->get("autosave_interval_seconds"))       autosave_interval_seconds = atoi(Config->get("autosave_interval_seconds"));
  if (Config->get("prebuffer_rows"))                  prebuffer_rows = atoi(Config->get("prebuffer_rows"));
  //    if (Config->get("do_fade"))                         do_fade = atoi(Config->get("do_fade"));
  //    FADEINOUT = do_fade;
  
  if (Config->get("send_panic_on_stop"))              auto_send_panic = getFlag("send_panic_on_stop");
  if (Config->get("midi_in_sync"))                    midi_in_sync = getFlag("midi_in_sync");
  if (Config->get("midi_in_sync_chase_tempo"))        midi_in_sync_chase_tempo = getFlag("midi_in_sync_chase_tempo");
  if (Config->get("ableton_link_enable"))             ableton_link_enable = getFlag("ableton_link_enable");
  if (Config->get("ableton_link_start_stop_sync"))    ableton_link_start_stop_sync = getFlag("ableton_link_start_stop_sync");
  if (Config->get("ableton_link_quantum"))            ableton_link_quantum = atoi(Config->get("ableton_link_quantum"));
  if (Config->get("ableton_link_offset_ms"))          sync_offset_ms = atoi(Config->get("ableton_link_offset_ms")); // legacy key
  if (Config->get("sync_offset_ms"))                  sync_offset_ms = atoi(Config->get("sync_offset_ms"));

  // Ableton Link wins if both Link and MIDI Sync are enabled
  if (ableton_link_enable) {
    midi_in_sync = 0;
    midi_in_sync_chase_tempo = 0;
  }

  if (ableton_link_quantum < 1)  ableton_link_quantum = 4;
  if (ableton_link_quantum > 16) ableton_link_quantum = 16;
  if (sync_offset_ms < 0)   sync_offset_ms = 0;
  if (sync_offset_ms > 500) sync_offset_ms = 500;
  
  full_screen = getFlag("fullscreen");                
  step_editing = getFlag("step_editing");
  auto_open_midi = getFlag("auto_open_midi");
  autoload_ztfile = getFlag("autoload_ztfile");
  centered_editing = getFlag("centered_edit");
  record_velocity = getFlag("record_velocity");
  if (Config->get("cc_draw_overwrite")) cc_draw_overwrite = getFlag("cc_draw_overwrite");
  if (Config->get("keyjazz_piano")) keyjazz_piano_layout = getFlag("keyjazz_piano");

  if(Config->get("default_directory"))                strcpy(default_directory, Config->get("default_directory"));
  if(Config->get("autoload_ztfile_filename"))         strcpy(autoload_ztfile_filename, Config->get("autoload_ztfile_filename"));

  window_icon[0] = '\0';
  if(Config->get("window_icon"))                      strncpy(window_icon, Config->get("window_icon"), MAX_PATH);

  // MIDI mappings: keys named "midi_map_<action>" each hold up to
  // ZT_MM_SLOTS_PER_ACTION space-separated tokens. Each token is
  // "SS,DD" (status hex, data1 hex) or "-" for an empty slot.
  // Action index is ZtAction (shared with the keybinding system).
  {
      char keybuf[64];
      ZtMmMappings *mm = zt_mm_get_mappings();
      for (int a = ZT_ACTION_NONE + 1; a < ZT_ACTION_COUNT; a++) {
          snprintf(keybuf, sizeof(keybuf), "midi_map_%s",
                   KeyBindings::actionName((ZtAction)a));
          char *raw = Config->get(keybuf);
          if (!raw) continue;
          // Reset to empty before parsing so a partial line doesn't
          // leave stale slots from a previous load.
          for (int s = 0; s < ZT_MM_SLOTS_PER_ACTION; s++) {
              mm->bindings[a][s] = ZtMmBinding{0, 0, 0};
          }
          int slot = 0;
          char *tok = raw;
          while (*tok && slot < ZT_MM_SLOTS_PER_ACTION) {
              while (*tok == ' ') tok++;
              if (!*tok) break;
              char *end = tok;
              while (*end && *end != ' ') end++;
              if (!(tok[0] == '-' && (end - tok) == 1)) {
                  unsigned int s_byte = 0, d_byte = 0;
                  if (sscanf(tok, "%2X,%2X", &s_byte, &d_byte) == 2) {
                      mm->bindings[a][slot].valid  = 1;
                      mm->bindings[a][slot].status = (unsigned char)s_byte;
                      mm->bindings[a][slot].data1  = (unsigned char)d_byte;
                  }
              }
              slot++;
              tok = end;
          }
      }
  }

  return(0) ;
}



// ------------------------------------------------------------------------------------------------
//
//
int ZTConf::getFlag(const char *key) {
    char *a = Config->get(key);
    if (a) {
        if (zcmp(a,"yes"))
            return 1;
        if (zcmp(a,"no"))
            return 0;
        int i = atoi(a);
        if (i>0)
            return 1;
    }
    return 0;
}

int ZTConf::save() {
    char s[512];    
    
    sprintf(s, "%d", screen_width);
    Config->set("screen_width", s);
    sprintf(s, "%d", screen_height);
    Config->set("screen_height", s);

    sprintf(s, "%.1f", zoom);
    Config->set("zoom", s);
    Config->set("scale_filter", scale_filter);

    sprintf(s, "%d", control_navigation_amount);
    Config->set("control_navigation_amount", s);

    sprintf(s, "%d", pattern_length);
    Config->set("default_pattern_length", s);

    sprintf(s, "%d", instrument_global_volume);
    Config->set("default_instrument_global_volume", s);
    sprintf(s, "%d", highlight_increment);
    Config->set("default_highlight_increment", s);
    sprintf(s, "%d", lowlight_increment);
    Config->set("default_lowlight_increment", s);

    ////////////////////////////////////////////////
    
#ifndef DISABLED_CONFIGURATION_VALUES
    sprintf(s, "%d", key_repeat_time);
    Config->set("key_repeat", s);
    sprintf(s, "%d", key_wait_time);
    Config->set("key_wait", s);
#endif
    sprintf(s, "%d", autosave_interval_seconds);
    Config->set("autosave_interval_seconds", s);
    sprintf(s, "%d", prebuffer_rows);
    Config->set("prebuffer_rows", s);
    sprintf(s, "%d", cur_edit_mode);
    Config->set("default_view_mode", s);
    snprintf(s, sizeof(s), "%d", playback_view);
    Config->set("playback_view", s);
    Config->set("playback_highlight_notes", playback_highlight_notes ? "yes" : "no");

    sprintf(s, "%d", post_load_page);
    Config->set("post_load_page", s);

    sprintf(s, "%d", note_audition_step_mode);
    Config->set("note_audition_step_mode", s);

    Config->set("ccizer_folder", ccizer_folder);
    Config->set("syx_folder",    syx_folder);
    Config->set("ccenv_folder",  ccenv_folder);
    sprintf(s, "%d", syx_recv_max_files);
    Config->set("syx_recv_max_files", s);

    Config->set("skin", skin);

    if (auto_send_panic)
        Config->set("send_panic_on_stop","yes");
    else
        Config->set("send_panic_on_stop","no");
    
    if (record_velocity)
        Config->set("record_velocity","yes");
    else
        Config->set("record_velocity","no");

    if (cc_draw_overwrite)
        Config->set("cc_draw_overwrite","yes");
    else
        Config->set("cc_draw_overwrite","no");

    if (keyjazz_piano_layout)
        Config->set("keyjazz_piano","yes");
    else
        Config->set("keyjazz_piano","no");

    if (midi_in_sync)
        Config->set("midi_in_sync","yes");
    else
        Config->set("midi_in_sync","no");

    if (midi_in_sync_chase_tempo)
        Config->set("midi_in_sync_chase_tempo","yes");
    else
        Config->set("midi_in_sync_chase_tempo","no");

    Config->set("ableton_link_enable", ableton_link_enable ? "yes" : "no");
    Config->set("ableton_link_start_stop_sync", ableton_link_start_stop_sync ? "yes" : "no");
    sprintf(s, "%d", ableton_link_quantum);
    Config->set("ableton_link_quantum", s);
    sprintf(s, "%d", sync_offset_ms);
    Config->set("sync_offset_ms", s);

    if (full_screen)
        Config->set("fullscreen","yes");
    else
        Config->set("fullscreen","no");

    if (auto_open_midi)
        Config->set("auto_open_midi","yes");
    else
        Config->set("auto_open_midi","no");

    if (step_editing)
        Config->set("step_editing","yes");
    else
        Config->set("step_editing","no");

    if (autoload_ztfile)
        Config->set("autoload_ztfile","yes");
    else
        Config->set("autoload_ztfile","no");

    if (centered_editing)
        Config->set("centered_edit","yes");
    else
        Config->set("centered_edit","no");

    sprintf(s, "%s", autoload_ztfile_filename);
    Config->set("autoload_ztfile_filename", s);

    sprintf(s, "%s", default_directory);
    Config->set("default_directory", s);

    g_keybindings.save(Config);

    // Save MIDI mappings (mirror of the load parser). Action index
    // is ZtAction; conf key uses the same action name as the
    // keybinding system so the two stay in sync.
    {
        char keybuf[64];
        char valbuf[64];
        ZtMmMappings *mm = zt_mm_get_mappings();
        for (int a = ZT_ACTION_NONE + 1; a < ZT_ACTION_COUNT; a++) {
            valbuf[0] = '\0';
            for (int sl = 0; sl < ZT_MM_SLOTS_PER_ACTION; sl++) {
                char tok[16];
                const ZtMmBinding *b = &mm->bindings[a][sl];
                if (b->valid) {
                    snprintf(tok, sizeof(tok), "%02X,%02X",
                             (unsigned)b->status, (unsigned)b->data1);
                } else {
                    snprintf(tok, sizeof(tok), "-");
                }
                if (sl > 0) strncat(valbuf, " ", sizeof(valbuf) - strlen(valbuf) - 1);
                strncat(valbuf, tok, sizeof(valbuf) - strlen(valbuf) - 1);
            }
            snprintf(keybuf, sizeof(keybuf), "midi_map_%s",
                     KeyBindings::actionName((ZtAction)a));
            Config->set(keybuf, valbuf);
        }
    }

    return Config->save(configuration_path().c_str()) ? 0 : -1;
}
