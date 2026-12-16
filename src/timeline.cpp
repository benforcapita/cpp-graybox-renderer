#include "timeline.h"

#include <algorithm>
#include <iomanip>
#include <iostream>

Timeline::Timeline(const Scene& scene) {
    for (auto& shot:scene.shots) {
        spans.push_back({int(spans.size())+1,total,total+shot.frames-1});
        total+=shot.frames;
    }
}

std::pair<int,int> Timeline::locate(int frame) const {
    if (frame<0 || frame>=total) throw Failure(2,"frame outside timeline");
    auto it=std::lower_bound(spans.begin(),spans.end(),frame,
        [](Span s,int n){ return s.end<n; });
    return {it->index,frame-it->start};
}

Json Timeline::info(const Scene& scene) const {
    Json::Array rows;
    double fps=scene.settings.fps;
    for (auto s:spans) {
        auto& shot=scene.shots[s.index-1];
        rows.emplace_back(Json::Object{{"index",s.index},{"name",shot.name},{"notes",shot.notes},
            {"start",s.start},{"end",s.end},{"frames",shot.frames},{"seconds",shot.frames/fps}});
    }
    return Json::Object{{"shots",rows},{"total_frames",total},{"seconds",total/fps}};
}

void Timeline::print(const Scene& scene) const {
    double fps=scene.settings.fps;
    std::cout << "Shot\tStart\tEnd\tFrames\tSeconds\tName / notes\n" << std::fixed << std::setprecision(2);
    for (auto s:spans) {
        auto& shot=scene.shots[s.index-1];
        std::cout << s.index << '\t' << s.start << '\t' << s.end << '\t' << shot.frames
                  << '\t' << shot.frames/fps << '\t' << shot.name << "  " << shot.notes << '\n';
    }
    std::cout << "Total: " << total << " frames, " << total/fps << " s\n";
}
