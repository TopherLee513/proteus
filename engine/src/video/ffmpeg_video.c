#include <proteus/video.h>
#include <proteus/sdl2_compat.h>

#include <SDL.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/error.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>

#include <stdio.h>
#include <stdlib.h>

static char video_error[256];

static int fail_ffmpeg(const char *operation, int code) {
    char detail[AV_ERROR_MAX_STRING_SIZE];
    av_strerror(code, detail, sizeof(detail));
    snprintf(video_error, sizeof(video_error), "%s: %s", operation, detail);
    return 1;
}

const char *proteus_video_error(void) { return video_error; }

static int present_frame(SDL_Renderer *renderer, SDL_Texture *texture,
                         AVFrame *frame, AVFrame *rgba,
                         struct SwsContext *scale, int width, int height,
                         Uint32 frame_delay) {
    SDL_Event event;
    int running = 1;
    int output_width, output_height;
    SDL_Rect destination;

    sws_scale(scale, (const unsigned char * const *)frame->data,
              frame->linesize, 0, height, rgba->data, rgba->linesize);
    if (SDL_UpdateTexture(texture, NULL, rgba->data[0], rgba->linesize[0]) != 0)
        return 1;
    SDL_GetRendererOutputSize(renderer, &output_width, &output_height);
    if (output_width <= 0 || output_height <= 0) return 1;
    destination.w = output_width;
    destination.h = (int)((double)height * output_width / width);
    if (destination.h > output_height) {
        destination.h = output_height;
        destination.w = (int)((double)width * output_height / height);
    }
    destination.x = (output_width - destination.w) / 2;
    destination.y = (output_height - destination.h) / 2;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    if (SDL_RenderCopy(renderer, texture, NULL, &destination) != 0) return 1;
    SDL_RenderPresent(renderer);

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT ||
            (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
            running = 0;
    }
    if (!running) return 2;
    SDL_Delay(frame_delay);
    return 0;
}

int proteus_video_play(const char *path, void *sdl_renderer) {
    AVFormatContext *format = NULL;
    AVCodecContext *decoder = NULL;
    AVPacket *packet = NULL;
    AVFrame *frame = NULL;
    AVFrame *rgba = NULL;
    struct SwsContext *scale = NULL;
    const AVCodec *codec;
    SDL_Renderer *renderer = (SDL_Renderer *)sdl_renderer;
    SDL_Texture *texture = NULL;
    unsigned char *pixels = NULL;
    AVRational rate;
    int video_stream;
    int result = 1;
    int code;
    int width, height;
    Uint32 frame_delay = 33;

    video_error[0] = '\0';
    if (!path || !renderer) {
        snprintf(video_error, sizeof(video_error), "missing video path or SDL renderer");
        return 1;
    }
    code = avformat_open_input(&format, path, NULL, NULL);
    if (code < 0) return fail_ffmpeg("open video", code);
    code = avformat_find_stream_info(format, NULL);
    if (code < 0) { fail_ffmpeg("read video streams", code); goto cleanup; }
    video_stream = av_find_best_stream(format, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    if (video_stream < 0) { fail_ffmpeg("find video stream", video_stream); goto cleanup; }
    codec = avcodec_find_decoder(format->streams[video_stream]->codecpar->codec_id);
    if (!codec) { snprintf(video_error, sizeof(video_error), "no decoder for selected video stream"); goto cleanup; }
    decoder = avcodec_alloc_context3(codec);
    if (!decoder) { snprintf(video_error, sizeof(video_error), "allocate video decoder failed"); goto cleanup; }
    code = avcodec_parameters_to_context(decoder, format->streams[video_stream]->codecpar);
    if (code < 0) { fail_ffmpeg("read video codec parameters", code); goto cleanup; }
    code = avcodec_open2(decoder, codec, NULL);
    if (code < 0) { fail_ffmpeg("open video decoder", code); goto cleanup; }
    width = decoder->width;
    height = decoder->height;
    rate = av_guess_frame_rate(format, format->streams[video_stream], NULL);
    if (rate.num > 0 && rate.den > 0) {
        double fps = av_q2d(rate);
        if (fps > 0.5 && fps < 1000.0) frame_delay = (Uint32)(1000.0 / fps);
    }
    scale = sws_getContext(width, height, decoder->pix_fmt,
                           width, height, AV_PIX_FMT_RGBA,
                           SWS_BILINEAR, NULL, NULL, NULL);
    if (!scale) { snprintf(video_error, sizeof(video_error), "create video pixel converter failed"); goto cleanup; }
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                SDL_TEXTUREACCESS_STREAMING, width, height);
    if (!texture) { snprintf(video_error, sizeof(video_error), "create video texture: %s", SDL_GetError()); goto cleanup; }
    frame = av_frame_alloc();
    rgba = av_frame_alloc();
    packet = av_packet_alloc();
    if (!frame || !rgba || !packet) { snprintf(video_error, sizeof(video_error), "allocate video frame buffers failed"); goto cleanup; }
    code = av_image_alloc(rgba->data, rgba->linesize, width, height, AV_PIX_FMT_RGBA, 1);
    if (code < 0) { fail_ffmpeg("allocate converted video frame", code); goto cleanup; }
    pixels = rgba->data[0];

    result = 0;
    while ((code = av_read_frame(format, packet)) >= 0) {
        if (packet->stream_index == video_stream) {
            code = avcodec_send_packet(decoder, packet);
            if (code < 0 && code != AVERROR(EAGAIN)) {
                result = fail_ffmpeg("submit video packet", code);
                av_packet_unref(packet);
                break;
            }
            while ((code = avcodec_receive_frame(decoder, frame)) >= 0) {
                int shown = present_frame(renderer, texture, frame, rgba, scale,
                                          width, height, frame_delay);
                av_frame_unref(frame);
                if (shown == 2) { code = AVERROR_EOF; break; }
                if (shown != 0) {
                    snprintf(video_error, sizeof(video_error), "present video frame: %s", SDL_GetError());
                    result = 1;
                    break;
                }
            }
            if (code != AVERROR(EAGAIN) && code != AVERROR_EOF && result == 0)
                result = fail_ffmpeg("decode video frame", code);
        }
        av_packet_unref(packet);
        if (result != 0 || code == AVERROR_EOF) break;
    }
    if (result == 0 && code != AVERROR_EOF && code < 0)
        result = fail_ffmpeg("read video packet", code);

cleanup:
    if (pixels) av_freep(&rgba->data[0]);
    if (packet) av_packet_free(&packet);
    if (frame) av_frame_free(&frame);
    if (rgba) av_frame_free(&rgba);
    if (scale) sws_freeContext(scale);
    if (decoder) avcodec_free_context(&decoder);
    if (format) avformat_close_input(&format);
    if (texture) SDL_DestroyTexture(texture);
    return result;
}
