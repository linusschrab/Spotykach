#pragma once

#include <algorithm>
#include "config.h"


namespace spotykach {

struct SkipRequest {
    float* rh;      //readhead
    float* ph;      //playhead
    size_t* ws;     //win size
    int32_t ls;     //loop start
    int32_t ll;     //loop length
    int32_t rb;     //in reverse rh = rb - ph
    float inc;      //play-head increment
    float wi;       //write-head increment (1.0 normally; matches inc in Reel overdub)
    int32_t wh;     //write head
    int32_t rs;     //record size
    bool is_rev;    //reverse
};


inline static void skip_write_head_fwd(SkipRequest r)
{
    /* wrapped read head */
    auto rh = static_cast<int32_t>(*r.rh) % r.rs;

    /* integer write head */
    auto wh = static_cast<int32_t>(r.wh);

    /* Relative speed: positive means play overtakes write, negative means write
       overtakes play.  When inc == wi (vari-speed Reel overdub) rel ≈ 0 and the
       heads are locked together — no adjustment needed. */
    auto rel = r.inc - r.wi;

    /* play overtaking write */
    if (rel > 0.001f) {
        if (wh < rh) wh += r.rs;
        auto ws = static_cast<size_t>((wh - rh) / rel);
        if (ws >= kMinimumWindowSize) {
            *r.ws = std::min(ws, kDefaultWindowSize);
        }
        else {
            wh = r.ls > r.wh ? r.wh + r.rs : r.wh;
            auto ph = wh - r.ls + 1;
            /* prevent escaping from the segment */
            if (ph < r.ll) {
                *r.ph = ph;
                *r.rh = wh + 1;
            }
        }
    }
    /* write overtaking play */
    else if (rel < -0.001f) {
        if (wh > rh) wh -= r.rs;
        auto ws = static_cast<size_t>((rh - wh) / -rel);
        if (ws >= kMinimumWindowSize) {
            *r.ws = std::min(ws, kDefaultWindowSize);
        }
        else {
            wh = r.ls > r.wh ? r.wh + r.rs : r.wh;
            *r.rh = wh - 1;
            *r.ph = *r.rh - r.ls;
        }
    }
    /* else: heads are synchronised — no adjustment required */
}

inline static void skip_write_head_rev(SkipRequest r)
{
    /* wrapped read head */
    auto rh = static_cast<int32_t>(*r.rh) % r.rs;
    while (rh < 0) rh += r.rs;

    /* write head */
    auto wh = static_cast<int32_t>(r.wh);
    auto wh_gt_rh = wh > rh;
    if (wh_gt_rh) wh -= r.rs;

    // In reverse the play head moves backward at r.inc while the write head
    // moves forward at r.wi, so their approach speed is r.wi + r.inc.
    auto ws = static_cast<size_t>((rh - wh) / (r.wi + r.inc));
    if (ws >= kMinimumWindowSize) {
        *r.ws = std::min(ws, *r.ws);
    }
    else {
        auto sh = (*r.rh > r.rs) ? r.rs : 0;
        
        rh = r.wh + sh - 1;
        auto ph = r.ls + r.rb - rh;

        /* prevent escaping from the segment */
        if (ph > 0) {
            *r.rh = rh;
            *r.ph = ph;
        }
    }
}

inline static void skip_write_head(SkipRequest r)
{
    if (r.is_rev) skip_write_head_rev(r);
    else skip_write_head_fwd(r);
}

};