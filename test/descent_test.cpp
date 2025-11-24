/*
 * Test for Descent II CUE file parsing with PREGAP+INDEX00 edge case.
 *
 * Copyright (c) 2025 Eric Helgeson (BlueSCSI)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "CUEParser.h"
#include <stdio.h>
#include <string.h>

int main()
{
    // The full Descent_II.cue file content
    // Track 2 has BOTH:
    // - PREGAP 00:02:00 (150 frames unstored)
    // - INDEX 00 to INDEX 01 gap of 1 second (75 frames stored)
    const char *cue_sheet = R"(FILE "Descent_II.bin" BINARY
  TRACK 01 MODE1/2352
    INDEX 01 00:00:00
  TRACK 02 AUDIO
    PREGAP 00:02:00
    INDEX 00 29:09:48
    INDEX 01 29:10:48
  TRACK 03 AUDIO
    INDEX 00 29:50:19
    INDEX 01 29:52:19
  TRACK 04 AUDIO
    INDEX 00 33:27:54
    INDEX 01 33:29:54
  TRACK 05 AUDIO
    INDEX 00 35:37:41
    INDEX 01 35:39:41
  TRACK 06 AUDIO
    INDEX 00 39:05:68
    INDEX 01 39:07:68
  TRACK 07 AUDIO
    INDEX 00 42:38:33
    INDEX 01 42:40:33
  TRACK 08 AUDIO
    INDEX 00 44:54:56
    INDEX 01 44:56:56
  TRACK 09 AUDIO
    INDEX 00 48:16:05
    INDEX 01 48:18:05
  TRACK 10 AUDIO
    INDEX 00 51:17:62
    INDEX 01 51:19:62
  TRACK 11 AUDIO
    INDEX 00 54:37:04
    INDEX 01 54:39:04
  TRACK 12 AUDIO
    INDEX 00 57:54:73
    INDEX 01 57:56:73
  TRACK 13 AUDIO
    INDEX 00 61:28:38
    INDEX 01 61:30:38
  TRACK 14 AUDIO
    INDEX 00 64:38:48
    INDEX 01 64:40:48
  TRACK 15 AUDIO
    INDEX 00 67:58:57
    INDEX 01 68:00:57
  TRACK 16 AUDIO
    INDEX 00 71:19:22
    INDEX 01 71:21:22
)";

    CUEParser parser(cue_sheet);

    printf("Parsing full Descent_II.cue file...\n\n");

    int track_count = 0;
    const CUETrackInfo *track;

    while ((track = parser.next_track()) != nullptr)
    {
        track_count++;
        printf("Track %d:\n", track->track_number);
        printf("  track_mode: %s\n", track->track_mode == CUETrack_AUDIO ? "AUDIO" : "MODE1/2352");
        printf("  file_offset: %lu (0x%lx)\n", track->file_offset, track->file_offset);
        printf("  track_start: %u, data_start: %u\n", track->track_start, track->data_start);
        printf("  unstored_pregap_length: %u\n", track->unstored_pregap_length);

        // Sanity check: file_offset should be reasonable (not overflowed)
        if (track->file_offset > 10000000000ULL) // 10GB is unreasonable for a CD image
        {
            printf("\n*** BUFFER OVERFLOW DETECTED on track %d! ***\n", track->track_number);
            printf("*** file_offset is unreasonably large: %lu bytes ***\n", track->file_offset);
            printf("*** This indicates integer underflow in the parser ***\n");
            return 1;
        }

        printf("\n");
    }

    printf("Successfully parsed %d tracks from Descent_II.cue\n", track_count);
    printf("All file offsets are within reasonable bounds.\n");
    printf("No buffer overflow detected!\n");

    return 0;
}
