#include <SDL2/SDL.h>
#include <SAASound.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SAMPLE_RATE 44100
#define CHUNK_FRAMES 1024
#define QUEUE_LIMIT 32768

static uint16_t le16(const uint8_t *p){
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t le32(const uint8_t *p){
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void wait_queue(SDL_AudioDeviceID dev){
    while(SDL_GetQueuedAudioSize(dev) > QUEUE_LIMIT){
        SDL_Delay(5);
    }
}

static void play_samples(SDL_AudioDeviceID dev, SAASND saa, unsigned long frames){
    uint8_t buf[CHUNK_FRAMES * 4];

    while(frames){
        unsigned long n = frames > CHUNK_FRAMES ? CHUNK_FRAMES : frames;
        wait_queue(dev);
        SAASNDGenerateMany(saa, buf, n);
        SDL_QueueAudio(dev, buf, (Uint32)(n * 4));
        frames -= n;
    }
}

int main(int argc, char **argv){
    if(argc != 2){
        fprintf(stderr, "usage: %s file.vgm\n", argv[0]);
        return 1;
    }

    FILE *f = fopen(argv[1], "rb");
    if(!f){
        perror("fopen");
        return 1;
    }

    if(fseek(f, 0, SEEK_END) != 0){
        perror("fseek");
        fclose(f);
        return 1;
    }

    long file_size = ftell(f);
    if(file_size < 0x40){
        fprintf(stderr, "not a VGM file\n");
        fclose(f);
        return 1;
    }

    rewind(f);
    uint8_t *data = malloc((size_t)file_size);
    if(!data){
        fclose(f);
        return 1;
    }

    if(fread(data, 1, (size_t)file_size, f) != (size_t)file_size){
        fprintf(stderr, "read failed\n");
        free(data);
        fclose(f);
        return 1;
    }
    fclose(f);

    if(memcmp(data, "Vgm ", 4) != 0){
        fprintf(stderr, "not a VGM file\n");
        free(data);
        return 1;
    }

    uint32_t version = le32(data + 0x08);
    uint32_t data_off = le32(data + 0x34);
    size_t pos = data_off ? 0x34 + data_off : 0x40;
    uint32_t clock = 0;

    if(version >= 0x171 && (size_t)file_size >= 0xCC){
        clock = le32(data + 0xC8);
    }
    if(!clock){
        clock = 8000000;
    }

    if(SDL_Init(SDL_INIT_AUDIO) != 0){
        fprintf(stderr, "%s\n", SDL_GetError());
        free(data);
        return 1;
    }

    SDL_AudioSpec want = {0};
    want.freq = SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;

    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if(!dev){
        fprintf(stderr, "%s\n", SDL_GetError());
        SDL_Quit();
        free(data);
        return 1;
    }

    SAASND saa = newSAASND();
    SAASNDSetSoundParameters(saa, SAAP_NOFILTER | SAAP_44100 | SAAP_16BIT | SAAP_STEREO);
    SAASNDSetSampleRate(saa, SAMPLE_RATE);
    SAASNDSetClockRate(saa, clock);
    SAASNDClear(saa);
    SDL_PauseAudioDevice(dev, 0);

    while(pos < (size_t)file_size){
        uint8_t op = data[pos++];

        switch(op){
        case 0x00:
            break;
        case 0x66:
            goto done;
        case 0xBD:
            if(pos + 2 > (size_t)file_size){
                goto done;
            }
            SAASNDWriteAddressData(saa, data[pos], data[pos + 1]);
            pos += 2;
            break;
        case 0x61:
            if(pos + 2 > (size_t)file_size){
                goto done;
            }
            play_samples(dev, saa, le16(data + pos));
            pos += 2;
            break;
        case 0x62:
            play_samples(dev, saa, 735);
            break;
        case 0x63:
            play_samples(dev, saa, 882);
            break;
        case 0x67:
            if(pos + 1 > (size_t)file_size){
                goto done;
            }
            if(data[pos] == 0x66){
                ++pos;
            }
            if(pos + 5 > (size_t)file_size){
                goto done;
            }
            ++pos;
            {
                uint32_t len = le32(data + pos);
                pos += 4;
                if(pos + len > (size_t)file_size){
                    goto done;
                }
                pos += len;
            }
            break;
        default:
            if(op >= 0x70 && op <= 0x7f){
                play_samples(dev, saa, (op & 0x0f) + 1);
            }
            else{
                fprintf(stderr, "unsupported VGM command 0x%02x at 0x%zx\n",
                        op, pos - 1);
                goto done;
            }
            break;
        }
    }

done:
    while(SDL_GetQueuedAudioSize(dev) > 0){
        SDL_Delay(10);
    }
    SDL_CloseAudioDevice(dev);
    deleteSAASND(saa);
    SDL_Quit();
    free(data);
    return 0;
}
