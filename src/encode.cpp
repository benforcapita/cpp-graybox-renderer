#include "encode.h"

#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <memory>
#include <spawn.h>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace {
using namespace std;
namespace fs=std::filesystem;
using Feed=function<void(int)>;

// C++17 has no process API. Keep POSIX descriptors and child lifetime here;
// user paths are argv entries, never shell syntax.
string ffmpeg(vector<string> args,const Feed& feed={}) {
    args.insert(args.begin(),"ffmpeg");
    vector<char*> argv;
    for (auto& arg:args) argv.push_back(arg.data());
    argv.push_back(nullptr);
    unique_ptr<FILE,decltype(&fclose)> log(tmpfile(),fclose);
    if (!log) throw Failure(6,"cannot capture FFmpeg diagnostics");
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions)) throw Failure(6,"cannot prepare FFmpeg");
    int fd=fileno(log.get()),pipefd[2]={-1,-1};
    int error=posix_spawn_file_actions_adddup2(&actions,fd,STDERR_FILENO);
    if (!error) error=posix_spawn_file_actions_adddup2(&actions,fd,STDOUT_FILENO);
    if (!error && feed) {
        if (pipe(pipefd)) error=errno;
        if (!error) error=posix_spawn_file_actions_adddup2(&actions,pipefd[0],STDIN_FILENO);
        if (!error) error=posix_spawn_file_actions_addclose(&actions,pipefd[1]);
    }
    pid_t pid;
    if (!error) error=posix_spawnp(&pid,"ffmpeg",&actions,nullptr,argv.data(),environ);
    posix_spawn_file_actions_destroy(&actions);
    if (pipefd[0]>=0) close(pipefd[0]);
    if (error) {
        if (pipefd[1]>=0) close(pipefd[1]);
        throw Failure(6,string("FFmpeg: ")+strerror(error));
    }
    exception_ptr problem;
    if (feed) {
        auto previous=signal(SIGPIPE,SIG_IGN);
        try { feed(pipefd[1]); } catch (...) { problem=current_exception(); }
        close(pipefd[1]);
        signal(SIGPIPE,previous);
    }
    int status;
    while (waitpid(pid,&status,0)<0)
        if (errno!=EINTR) throw Failure(6,"FFmpeg wait failed");
    fseek(log.get(),0,SEEK_END);
    long length=ftell(log.get());
    long limit=WIFEXITED(status) && WEXITSTATUS(status)==0 ? 262144 : 2048;
    if (length<0) throw Failure(6,"cannot read FFmpeg log");
    size_t size=size_t(min(length,limit));
    fseek(log.get(),length-long(size),SEEK_SET);
    string text(size,'\0');
    text.resize(fread(text.data(),1,size,log.get()));
    if (problem) rethrow_exception(problem);
    if (!WIFEXITED(status) || WEXITSTATUS(status)!=0) throw Failure(6,"FFmpeg failed: "+text);
    return text;
}

void video(vector<string> args,const fs::path& out,bool force,const Feed& feed={}) {
    prepare(out,force);
    args.insert(args.end(),{"-an","-c:v","libx264","-pix_fmt","yuv420p","-crf","18",
        "-movflags","+faststart","-f","mp4",force ? "-y" : "-n",fs::absolute(out).string()});
    ffmpeg(std::move(args),feed);
    if (!fs::exists(out) || !fs::file_size(out)) throw Failure(6,"FFmpeg produced no video");
}
}

std::string ffmpegVersion() {
    auto text=ffmpeg({"-version"});
    return text.substr(0,text.find('\n'));
}

bool hasEncoder() {
    std::istringstream list(ffmpeg({"-hide_banner","-encoders"}));
    std::string line,flags,name;
    while (std::getline(list,line)) {
        std::istringstream fields(line);
        if ((fields>>flags>>name) && name=="libx264") return true;
    }
    return false;
}

void encode(const fs::path& frames,int first,int count,int fps,const fs::path& output,bool force) {
    if (!count) {
        if (!fs::is_directory(frames)) throw Failure(4,"cannot open "+frames.string());
        std::set<int> numbers;
        for (auto& entry:fs::directory_iterator(frames)) {
            auto name=entry.path().filename().string();
            if (name.size()==16 && name.substr(0,6)=="frame_" && name.substr(12)==".png" &&
                name.substr(6,6).find_first_not_of("0123456789")==std::string::npos && entry.is_regular_file())
                numbers.insert(std::stoi(name.substr(6,6)));
        }
        if (numbers.empty()) throw Failure(4,"no frame_NNNNNN.png files");
        first=*numbers.begin(); count=int(numbers.size());
        if (*numbers.rbegin()-first+1!=count) throw Failure(4,"gap in frame sequence");
    }
    std::string pattern;
    for (char c:fs::absolute(frames).string()) {
        if (c=='%') pattern+='%';
        pattern+=c;
    }
    video({"-hide_banner","-loglevel","error","-nostdin","-framerate",std::to_string(fps),
           "-start_number",std::to_string(first),"-i",pattern+"/frame_%06d.png",
           "-frames:v",std::to_string(count)},output,force);
}

void streamVideo(const Settings& s,int first,int last,const fs::path& out,bool force,
                 const std::function<Image(int)>& produce) {
    video({"-hide_banner","-loglevel","error","-f","rawvideo","-pix_fmt","rgb24","-video_size",
           std::to_string(s.width)+"x"+std::to_string(s.height),"-framerate",std::to_string(s.fps),
           "-i","pipe:0"},out,force,[&](int fd){
        for (int i=first;i<=last;++i) {
            auto image=produce(i);
            size_t pos=0;
            while (pos<image.rgb.size()) {
                auto n=write(fd,image.rgb.data()+pos,image.rgb.size()-pos);
                if (n<0 && errno==EINTR) continue;
                if (n<0 && errno==EPIPE) return;
                if (n<=0) throw Failure(6,"FFmpeg input failed");
                pos+=size_t(n);
            }
        }
    });
}

void sheet(Scene scene,const Timeline& t,Style style,const std::string& out,bool force) {
    auto& s=scene.settings;
    double scale=std::min(480./s.width,320./s.height);
    s.width=std::max(2,int(s.width*scale)); s.height=std::max(2,int(s.height*scale));
    int stride=s.height+28;
    int width=std::max(240,s.width);
    if (stride*t.spans.size()>16384) throw Failure(3,"sheet exceeds 16384 pixels high");
    Image result(3*width,stride*int(t.spans.size()));
    for (auto span:t.spans) {
        int frames[]={span.start,(span.start+span.end+1)/2,span.end};
        const char* names[]={"START","MIDDLE","END"};
        for (int i=0;i<3;++i) {
            auto tile=frame(scene,t,frames[i],style);
            int left=i*width,top=(span.index-1)*stride;
            for (int y=0;y<s.height;++y) {
                auto dest=result.rgb.begin()+3*((top+y)*result.w+left+(width-s.width)/2);
                std::copy_n(tile.rgb.begin()+3*y*s.width,3*s.width,dest);
            }
            label(result,left,top+s.height+3,2,"SH "+padded(span.index,2)+" "+names[i]+" / F "+padded(frames[i],3));
        }
    }
    auto path=out.empty() ? versionDir(scene.name)/("sheet_"+style.name()+".png") : fs::path(out);
    prepare(path,force);
    auto data=png(result);
    save(path,data.data(),data.size());
    std::cout << path.string() << '\n';
}
