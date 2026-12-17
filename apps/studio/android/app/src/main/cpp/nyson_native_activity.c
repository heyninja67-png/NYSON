#include <android_native_app_glue.h>
#include <android/asset_manager.h>
#include <android/native_activity.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>
#define TAG "NysonNative"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,TAG,__VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,TAG,__VA_ARGS__)
typedef struct { struct android_app *app; EGLDisplay d; EGLSurface s; EGLContext c; EGLConfig cfg; int w,h; int in_fd,out_fd; pid_t pid; char line[8192]; size_t used; int ready; } Host;
static int mkpath(const char *p){char b[1024];size_t n=strlen(p);if(n>=sizeof(b))return -1;memcpy(b,p,n+1);for(size_t i=1;i<n;i++)if(b[i]=='/'){b[i]=0;mkdir(b,0700);b[i]='/';}return mkdir(b,0700)==0||errno==EEXIST?0:-1;}
static int copy_file(AAssetManager*m,const char*a,const char*d){AAsset*x=AAssetManager_open(m,a,AASSET_MODE_STREAMING);if(!x)return -1;char p[1024];snprintf(p,sizeof(p),"%s",d);char*q=strrchr(p,'/');if(q){*q=0;mkpath(p);}FILE*f=fopen(d,"wb");if(!f){AAsset_close(x);return -1;}char b[16384];int n;while((n=AAsset_read(x,b,sizeof(b)))>0)if(fwrite(b,1,n,f)!=(size_t)n){fclose(f);AAsset_close(x);return -1;}fclose(f);AAsset_close(x);return 0;}
static int copy_tree(AAssetManager*m,const char*a,const char*d){AAssetDir*dir=AAssetManager_openDir(m,a);if(!dir)return copy_file(m,a,d);const char*n;int count=0;mkpath(d);while((n=AAssetDir_getNextFileName(dir))){char ca[1024],cd[1024];snprintf(ca,sizeof(ca),"%s/%s",a,n);snprintf(cd,sizeof(cd),"%s/%s",d,n);AAsset*probe=AAssetManager_open(m,ca,AASSET_MODE_BUFFER);if(probe){AAsset_close(probe);if(copy_file(m,ca,cd)==0)count++;}else if(copy_tree(m,ca,cd)==0)count++;}AAssetDir_close(dir);return count?0:-1;}
static int start_runner(Host*h){const char*r=h->app->activity->internalDataPath;char src[1024],apps[1024],exe[1024],asset[128];struct utsname u;const char*abi="arm64-v8a";if(uname(&u)==0&&strstr(u.machine,"x86_64"))abi="x86_64";snprintf(src,sizeof(src),"%s/src",r);snprintf(apps,sizeof(apps),"%s/apps",r);snprintf(exe,sizeof(exe),"%s/nyson",r);snprintf(asset,sizeof(asset),"runtime/%s/nyson",abi);AAssetManager*m=h->app->activity->assetManager;if(copy_tree(m,"src",src)||copy_tree(m,"apps",apps)||copy_file(m,asset,exe)){LOGE("asset extraction failed for %s",abi);return -1;}chmod(exe,0700);int to[2],from[2];if(pipe(to)||pipe(from)){LOGE("pipe: %s",strerror(errno));return -1;}pid_t p=fork();if(p<0){LOGE("fork: %s",strerror(errno));return -1;}if(!p){dup2(to[0],0);dup2(from[1],1);close(to[0]);close(to[1]);close(from[0]);close(from[1]);chdir(r);execl(exe,"nyson","eval","apps/studio/runner.nys",(char*)0);_exit(127);}close(to[0]);close(from[1]);h->in_fd=to[1];h->out_fd=from[0];h->pid=p;fcntl(h->out_fd,F_SETFL,O_NONBLOCK);LOGI("Nyson runner started pid=%d abi=%s",p,abi);return 0;}
static void protocol(Host*h,const char*l){if(!strcmp(l,"READY")){h->ready=1;LOGI("Nyson runtime READY");}else if(!strncmp(l,"EFFECT\t",7))LOGI("Nyson effect: %s",l+7);else if(!strncmp(l,"ERROR",5))LOGE("Nyson: %s",l);}
static void read_runner(Host*h){if(h->out_fd<0)return;char b[4096];ssize_t n;while((n=read(h->out_fd,b,sizeof(b)))>0)for(ssize_t i=0;i<n;i++){if(b[i]=='\n'){h->line[h->used]=0;protocol(h,h->line);h->used=0;}else if(h->used+1<sizeof(h->line))h->line[h->used++]=b[i];else h->used=0;}}
static void egl_end(Host*h){if(h->d!=EGL_NO_DISPLAY){eglMakeCurrent(h->d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(h->c!=EGL_NO_CONTEXT)eglDestroyContext(h->d,h->c);if(h->s!=EGL_NO_SURFACE)eglDestroySurface(h->d,h->s);eglTerminate(h->d);}h->d=EGL_NO_DISPLAY;h->s=EGL_NO_SURFACE;h->c=EGL_NO_CONTEXT;}
static int egl_start(Host*h){const EGLint a[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};const EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};EGLint n,fmt;h->d=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(h->d==EGL_NO_DISPLAY||!eglInitialize(h->d,0,0))return -1;if(!eglChooseConfig(h->d,a,&h->cfg,1,&n)||!n)return -1;eglGetConfigAttrib(h->d,h->cfg,EGL_NATIVE_VISUAL_ID,&fmt);ANativeWindow_setBuffersGeometry(h->app->window,0,0,fmt);h->s=eglCreateWindowSurface(h->d,h->cfg,h->app->window,0);h->c=eglCreateContext(h->d,h->cfg,EGL_NO_CONTEXT,ca);if(h->s==EGL_NO_SURFACE||h->c==EGL_NO_CONTEXT||!eglMakeCurrent(h->d,h->s,h->s,h->c))return -1;eglQuerySurface(h->d,h->s,EGL_WIDTH,&h->w);eglQuerySurface(h->d,h->s,EGL_HEIGHT,&h->h);return 0;}
static void draw(Host*h){if(h->d==EGL_NO_DISPLAY||h->s==EGL_NO_SURFACE)return;glViewport(0,0,h->w,h->h);glClearColor(.035f,.051f,.086f,1);glClear(GL_COLOR_BUFFER_BIT);eglSwapBuffers(h->d,h->s);}
static void command(android_app*a,int32_t c){Host*h=a->userData;switch(c){case APP_CMD_INIT_WINDOW:if(a->window&&egl_start(h)==0)LOGI("Native surface %dx%d",h->w,h->h);else LOGE("EGL initialization failed");break;case APP_CMD_TERM_WINDOW:egl_end(h);break;case APP_CMD_WINDOW_RESIZED:if(h->d!=EGL_NO_DISPLAY){eglQuerySurface(h->d,h->s,EGL_WIDTH,&h->w);eglQuerySurface(h->d,h->s,EGL_HEIGHT,&h->h);}break;default:break;}}
void android_main(android_app*a){app_dummy();Host h;memset(&h,0,sizeof(h));h.app=a;h.d=EGL_NO_DISPLAY;h.s=EGL_NO_SURFACE;h.c=EGL_NO_CONTEXT;h.in_fd=h.out_fd=-1;h.pid=-1;a->userData=&h;a->onAppCmd=command;start_runner(&h);while(!a->destroyRequested){int events;struct android_poll_source *source;int timeout=h.out_fd>=0?16:-1;while(ALooper_pollOnce(timeout,0,&events,(void**)&source)>=0){if(source)source->process(a,source);if(a->destroyRequested)break;timeout=0;}read_runner(&h);draw(&h);}if(h.in_fd>=0){write(h.in_fd,"QUIT\n",5);close(h.in_fd);}if(h.pid>0){int s;if(waitpid(h.pid,&s,WNOHANG)==0){kill(h.pid,SIGTERM);waitpid(h.pid,&s,0);}}if(h.out_fd>=0)close(h.out_fd);egl_end(&h);}
