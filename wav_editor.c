#include <stdio.h>
#include <stdlib.h>
#include <stdint.h> // For fixed-width types like int16_t
#include <string.h>

// A simplified WAVE file header structure (44 bytes)
typedef struct {
    char     riff[4];        // "RIFF"
    uint32_t fileSize;
    char     wave[4];        // "WAVE"
    char     fmt[4];         // "fmt "
    uint32_t fmt_size;       // 16 for PCM
    uint16_t audio_format;   // 1 for PCM
    uint16_t num_channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
    char     data_chunk_header[4]; // "data"
    uint32_t data_chunk_size;
} WavHeader;

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <input.wav> <output.wav> <volume_factor>\n", argv[0]);
        fprintf(stderr, "Example: %s input.wav output.wav 1.5  (to increase volume by 50%%)\n", argv[0]);
        return 1;
    }

    float volume_factor = atof(argv[3]);
    if (volume_factor < 0) {
        fprintf(stderr, "Volume factor must be non-negative.\n");
        return 1;
    }

    FILE *fin = fopen(argv[1], "rb");
    if (!fin) { perror("Error opening input file"); return 1; }
    
    WavHeader header;
    fread(&header, sizeof(WavHeader), 1, fin);

    // --- Validate the file format ---
    if (strncmp(header.riff, "RIFF", 4) != 0 || strncmp(header.wave, "WAVE", 4) != 0) {
        fprintf(stderr, "Error: The input is not a valid WAVE file.\n");
        fclose(fin); return 1;
    }
    if (header.audio_format != 1 || header.bits_per_sample != 16) {
         fprintf(stderr, "Error: This tool only supports uncompressed 16-bit PCM WAVE files.\n");
         fclose(fin); return 1;
    }
    
    // Allocate memory for the audio data
    int16_t *audio_data = malloc(header.data_chunk_size);
    if (!audio_data) {
        fprintf(stderr, "Error: Could not allocate memory for audio data.\n");
        fclose(fin); return 1;
    }

    // Read the audio data into the buffer
    fread(audio_data, header.data_chunk_size, 1, fin);
    fclose(fin);
    
    long num_samples = header.data_chunk_size / sizeof(int16_t);

    // --- Manipulate the audio ---
    for (long i = 0; i < num_samples; i++) {
        // Apply volume factor
        float sample = (float)audio_data[i] * volume_factor;

        // Clipping: Prevent the value from going out of the 16-bit range
        if (sample > 32767.0f) {
            sample = 32767.0f;
        } else if (sample < -32768.0f) {
            sample = -32768.0f;
        }
        audio_data[i] = (int16_t)sample;
    }
    
    // --- Write the new file ---
    FILE *fout = fopen(argv[2], "wb");
    if (!fout) { perror("Error creating output file"); free(audio_data); return 1; }

    // Write the original header and the modified data
    fwrite(&header, sizeof(WavHeader), 1, fout);
    fwrite(audio_data, header.data_chunk_size, 1, fout);
    
    fclose(fout);
    free(audio_data);
    
    printf("Successfully applied volume factor %.2f to '%s' and saved as '%s'.\n", volume_factor, argv[1], argv[2]);
    return 0;
}