#include "CUEParser.h"
#include <stdio.h>
#include <string.h>

/* Unit test helpers */
#define COMMENT(x) printf("\n----" x "----\n");
#define TEST(x) \
    if (!(x)) { \
        fprintf(stderr, "\033[31;1mFAILED:\033[22;39m %s:%d %s\n", __FILE__, __LINE__, #x); \
        status = false; \
    } else { \
        printf("\033[32;1mOK:\033[22;39m %s\n", #x); \
    }

bool test_basics()
{
    bool status = true;
    const char *cue_sheet = R"(
FILE "Image Name.bin" BINARY
  TRACK 01 MODE1/2048
    INDEX 01 00:00:00
  TRACK 02 AUDIO
    PREGAP 00:02:00
    INDEX 01 02:47:20
  TRACK 03 AUDIO
    INDEX 00 07:55:58
    INDEX 01 07:55:65
FILE "Sound.wav" WAVE
  TRACK 11 AUDIO
    INDEX 00 00:00:00
    INDEX 01 00:02:00
    )";

    CUEParser parser(cue_sheet);

    COMMENT("test_basics()");
    COMMENT("Test TRACK 01 (data)");
    const CUETrackInfo *track = parser.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(strcmp(track->filename, "Image Name.bin") == 0);
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == 0);
        TEST(track->track_number == 1);
        TEST(track->track_mode == CUETrack_MODE1_2048);
        TEST(track->sector_length == 2048);
        TEST(track->unstored_pregap_length == 0);
        TEST(track->data_start == 0);
    }

    COMMENT("Test TRACK 02 (audio with pregap)");
    track = parser.next_track();
    TEST(track != NULL);
    uint32_t start2 = ((2 * 60) + 47) * 75 + 20;
    uint32_t pregap_offset = 2 * 75;
    if (track)
    {
        TEST(strcmp(track->filename, "Image Name.bin") == 0);
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == 2048 * start2);
        TEST(track->track_number == 2);
        TEST(track->track_mode == CUETrack_AUDIO);
        TEST(track->sector_length == 2352);
        TEST(track->unstored_pregap_length == pregap_offset);
        TEST(track->data_start == start2 + pregap_offset);
    }

    COMMENT("Test TRACK 03 (audio with index 0)");
    track = parser.next_track();
    TEST(track != NULL);
    uint32_t start3_i0 = ((7 * 60) + 55) * 75 + 58;
    uint32_t start3_i1 = ((7 * 60) + 55) * 75 + 65;
    if (track)
    {
        TEST(strcmp(track->filename, "Image Name.bin") == 0);
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == 2048 * start2 + 2352 * (start3_i1 - start2));
        TEST(track->track_number == 3);
        TEST(track->track_mode == CUETrack_AUDIO);
        TEST(track->sector_length == 2352);
        TEST(track->track_start == start3_i0 + pregap_offset);
        TEST(track->data_start == start3_i1 + pregap_offset);
    }

    COMMENT("Test TRACK 11 (audio from wav)");
    uint32_t track03_lba_length = 4 * 75;
    uint32_t prev_data_start = track->data_start;
    // Because the FILE restarts MSF locations we need the lba offset it starts at
    uint32_t zeroed_lba_offset = prev_data_start + track03_lba_length;
    track = parser.next_track(track->file_offset + track03_lba_length * 2352);
    TEST(track != NULL);
    uint32_t start11_i0 = zeroed_lba_offset + 0;
    uint32_t start11_i1 = zeroed_lba_offset + (2 * 75);
    if (track)
    {
        TEST(strcmp(track->filename, "Sound.wav") == 0);
        TEST(track->file_mode == CUEFile_WAVE);
        TEST(track->file_offset == 0);
        TEST(track->track_number == 11);
        TEST(track->track_mode == CUETrack_AUDIO);
        TEST(track->sector_length == 0);
        TEST(track->track_start == start11_i0 + pregap_offset);
        TEST(track->data_start == start11_i1 + pregap_offset);
    }

    COMMENT("Test end of file");
    track = parser.next_track();
    TEST(track == NULL);

    COMMENT("Test restart");
    parser.restart();
    track = parser.next_track();
    TEST(track != NULL && track->track_number == 1);

    return status;
}

bool test_datatracks()
{
    bool status = true;
    const char *cue_sheet = R"(
FILE "beos-5.0.3-professional-gobe.bin" BINARY
TRACK 01 MODE1/2352
    INDEX 01 00:00:00
TRACK 02 MODE1/2352
    INDEX 01 10:48:58
TRACK 03 MODE1/2352
    INDEX 01 46:07:03
    )";

    CUEParser parser(cue_sheet);

    COMMENT("test_datatracks()");
    COMMENT("Test TRACK 01 (data)");
    const CUETrackInfo *track = parser.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(strcmp(track->filename, "beos-5.0.3-professional-gobe.bin") == 0);
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == 0);
        TEST(track->track_number == 1);
        TEST(track->track_mode == CUETrack_MODE1_2352);
        TEST(track->sector_length == 2352);
        TEST(track->unstored_pregap_length == 0);
        TEST(track->data_start == 0);
        TEST(track->track_start == 0);
    }

    COMMENT("Test TRACK 02 (data)");
    track = parser.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == 0x6D24560);
        TEST(track->track_number == 2);
        TEST(track->track_mode == CUETrack_MODE1_2352);
        TEST(track->sector_length == 2352);
        TEST(track->unstored_pregap_length == 0);
        TEST(track->data_start == ((10 * 60) + 48) * 75 + 58);
        TEST(track->track_start == ((10 * 60) + 48) * 75 + 58);
    }

    COMMENT("Test TRACK 03 (data)");
    track = parser.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == 0x1D17E780);
        TEST(track->track_number == 3);
        TEST(track->track_mode == CUETrack_MODE1_2352);
        TEST(track->sector_length == 2352);
        TEST(track->unstored_pregap_length == 0);
        TEST(track->data_start == ((46 * 60) + 7) * 75 + 3);
        TEST(track->track_start == ((46 * 60) + 7) * 75 + 3);
    }

    track = parser.next_track();
    TEST(track == NULL);

    return status;
}

bool test_datatrackpregap()
{
    bool status = true;
    const char *cue_sheet = R"(
FILE "issue422.bin" BINARY
  TRACK 01 AUDIO
    INDEX 01 00:00:00
  TRACK 02 MODE1/2352
    PREGAP 00:02:00
    INDEX 01 01:06:19
    )";

    CUEParser parser(cue_sheet);

    COMMENT("test_datatrackpregap()");
    COMMENT("Test TRACK 01 (audio)");
    const CUETrackInfo *track = parser.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(strcmp(track->filename, "issue422.bin") == 0);
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == 0);
        TEST(track->file_index == 1);
        TEST(track->track_number == 1);
        TEST(track->track_mode == CUETrack_AUDIO);
        TEST(track->sector_length == 2352);
        TEST(track->unstored_pregap_length == 0);
        TEST(track->data_start == 0);
        TEST(track->track_start == 0);
    }

    COMMENT("Test TRACK 02 (data)");
    track = parser.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(strcmp(track->filename, "issue422.bin") == 0);
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == 0xB254B0);
        TEST(track->file_index == 1);
        TEST(track->track_number == 2);
        TEST(track->track_mode == CUETrack_MODE1_2352);
        TEST(track->sector_length == 2352);
        TEST(track->unstored_pregap_length == 75 * 2);
        TEST(track->data_start == (60 + 6 + 2) * 75 + 19);
        TEST(track->track_start == (60 + 6) * 75 + 19);
    }

    track = parser.next_track();
    TEST(track == NULL);

    return status;
}

bool test_multifile()
{
    bool status = true;
    const char *cue_sheet = R"(
CATALOG 0000000000000
FILE "track1.bin" BINARY
  TRACK 01 MODE1/2352
    INDEX 01 00:00:00
FILE "track2.bin" BINARY
  TRACK 02 MODE1/2352
    INDEX 00 00:00:00
    INDEX 01 00:02:01
    )";

    CUEParser parser(cue_sheet);

    COMMENT("test_multifile()");
    COMMENT("Test TRACK 01 (data)");
    const CUETrackInfo *track = parser.next_track(0);
    TEST(track != NULL);
    if (track)
    {
        TEST(strcmp(track->filename, "track1.bin") == 0);
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == 0);
        TEST(track->file_index == 1);
        TEST(track->track_number == 1);
        TEST(track->track_mode == CUETrack_MODE1_2352);
        TEST(track->sector_length == 2352);
        TEST(track->unstored_pregap_length == 0);
        TEST(track->data_start == 0);
        TEST(track->track_start == 0);
    }

    COMMENT("Test TRACK 02 (data)");
    track = parser.next_track(2352 * 301); // track1.bin size 707952 bytes
    TEST(track != NULL);
    if (track)
    {
        TEST(strcmp(track->filename, "track2.bin") == 0);
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == (2 * 75 + 1) * 2352);
        TEST(track->file_index == 2);
        TEST(track->track_number == 2);
        TEST(track->track_mode == CUETrack_MODE1_2352);
        TEST(track->sector_length == 2352);
        TEST(track->unstored_pregap_length == 0);
        TEST(track->data_start == (4 + 2) * 75 + 1 + 1);
        TEST(track->track_start == 4 * 75 + 1);
    }

    track = parser.next_track(14594160);
    TEST(track == NULL);

    return status;
}

bool test_dot_slash_removal()
{
    bool status = true;
    const char *cue_sheet = R"(
CATALOG 0000000000000
FILE "./track1.bin" BINARY
  TRACK 01 MODE1/2352
    INDEX 01 00:00:00
FILE ".\track2.bin" BINARY
  TRACK 02 MODE1/2352
    INDEX 00 00:00:00
    INDEX 01 00:02:01
    )";

    CUEParser parser(cue_sheet);
    COMMENT("test_dot_slash_removal()");
    COMMENT("Test TRACK 01 (data)");
    const CUETrackInfo *track = parser.next_track(0);
    TEST(track != NULL);
    if (track)
    {
        TEST(strcmp(track->filename, "track1.bin") == 0);
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == 0);
        TEST(track->file_index == 1);
        TEST(track->track_number == 1);
        TEST(track->track_mode == CUETrack_MODE1_2352);
        TEST(track->sector_length == 2352);
        TEST(track->unstored_pregap_length == 0);
        TEST(track->data_start == 0);
        TEST(track->track_start == 0);
    }

    COMMENT("Test TRACK 02 (data)");
    track = parser.next_track(2352 * 301); // track1.bin size 707952 bytes
    TEST(track != NULL);
    if (track)
    {
        TEST(strcmp(track->filename, "track2.bin") == 0);
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == (2 * 75 + 1) * 2352);
        TEST(track->file_index == 2);
        TEST(track->track_number == 2);
        TEST(track->track_mode == CUETrack_MODE1_2352);
        TEST(track->sector_length == 2352);
        TEST(track->unstored_pregap_length == 0);
        TEST(track->data_start == (4 + 2) * 75 + 1 + 1);
        TEST(track->track_start == 4 * 75 + 1);
    }
    return status;
}

bool test_long_filename()
{
    bool status = true;
    const char *cue_sheet = R"(
CATALOG 0000000000000
FILE "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.bin" BINARY
  TRACK 01 MODE1/2352
    INDEX 01 00:00:00
    )";

    CUEParser parser(cue_sheet);
    COMMENT("test_long_filename()");
    COMMENT("Test TRACK 01 (data)");
    const CUETrackInfo *track = parser.next_track(0);
    TEST(track != NULL);
    if (track)
    {
        TEST(strcmp(track->filename, "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.bin") == 0);
        TEST(track->file_mode == CUEFile_BINARY);
        TEST(track->file_offset == 0);
        TEST(track->file_index == 1);
        TEST(track->track_number == 1);
        TEST(track->track_mode == CUETrack_MODE1_2352);
        TEST(track->sector_length == 2352);
        TEST(track->unstored_pregap_length == 0);
        TEST(track->data_start == 0);
        TEST(track->track_start == 0);
    }
    return status;
}

bool test_pregap_with_index00()
{
    bool status = true;

    // Test case 1: Track with BOTH PREGAP and INDEX 00 where stored gap < unstored pregap
    // This is the Descent II scenario that caused the buffer overflow
    const char *cue_sheet1 = R"(
FILE "Descent_II.bin" BINARY
  TRACK 01 MODE1/2352
    INDEX 01 00:00:00
  TRACK 02 AUDIO
    PREGAP 00:02:00
    INDEX 00 29:09:48
    INDEX 01 29:10:48
  TRACK 03 AUDIO
    INDEX 00 29:50:19
    INDEX 01 29:52:19
    )";

    CUEParser parser1(cue_sheet1);
    COMMENT("test_pregap_with_index00()");
    COMMENT("Test TRACK 01 (data)");
    const CUETrackInfo *track = parser1.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(track->track_number == 1);
        TEST(track->track_mode == CUETrack_MODE1_2352);
        TEST(track->file_offset == 0);
    }

    COMMENT("Test TRACK 02 (PREGAP + INDEX 00, stored < unstored)");
    track = parser1.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(track->track_number == 2);
        TEST(track->track_mode == CUETrack_AUDIO);
        TEST(track->unstored_pregap_length == 150); // 00:02:00 = 2*75 frames
        // INDEX 00 at 29:09:48 = (29*60 + 9)*75 + 48 = 131223
        // INDEX 01 at 29:10:48 = (29*60 + 10)*75 + 48 = 131298
        // Stored gap = 75 frames, unstored = 150 frames
        // Since stored < unstored, file_offset should not advance (gap is virtual)
        TEST(track->track_start == 131223);
        TEST(track->data_start == 131298);
        // File offset should be reasonable (not overflowed)
        TEST(track->file_offset < 1000000000); // Must be less than 1GB (sanity check)
        // Actual expected offset: track1 size = 131223 * 2352 bytes
        uint64_t expected_offset = (uint64_t)131223 * 2352;
        TEST(track->file_offset == expected_offset);
    }

    COMMENT("Test TRACK 03 (INDEX 00 only, no PREGAP command)");
    track = parser1.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(track->track_number == 3);
        TEST(track->track_mode == CUETrack_AUDIO);
        TEST(track->unstored_pregap_length == 0);
        // This track has 2-second stored pregap (150 frames)
        // INDEX 00 at 29:50:19 = (29*60 + 50)*75 + 19 = 134269
        // INDEX 01 at 29:52:19 = (29*60 + 52)*75 + 19 = 134419
        TEST(track->track_start == 134419); // cumulative_offset adds 150 from track 2
        TEST(track->data_start == 134569); // 134419 + 150
        TEST(track->file_offset < 1000000000); // Sanity check
    }

    // Test case 2: Track with BOTH PREGAP and INDEX 00 where stored gap > unstored pregap
    const char *cue_sheet2 = R"(
FILE "test.bin" BINARY
  TRACK 01 MODE1/2048
    INDEX 01 00:00:00
  TRACK 02 AUDIO
    PREGAP 00:01:00
    INDEX 00 05:00:00
    INDEX 01 05:03:00
    )";

    CUEParser parser2(cue_sheet2);
    COMMENT("Test TRACK 02 (PREGAP + INDEX 00, stored > unstored)");
    track = parser2.next_track(); // Track 1
    TEST(track != NULL);

    track = parser2.next_track(); // Track 2
    TEST(track != NULL);
    if (track)
    {
        TEST(track->track_number == 2);
        TEST(track->track_mode == CUETrack_AUDIO);
        TEST(track->unstored_pregap_length == 75); // 00:01:00 = 75 frames
        // INDEX 00 at 05:00:00 = 5*60*75 = 22500
        // INDEX 01 at 05:03:00 = 5*60*75 + 3*75 = 22725
        // Stored gap = 225 frames, unstored = 75 frames
        // File should advance by (225 - 75) = 150 frames
        uint32_t stored_gap = 225 - 75; // 150 frames
        uint64_t expected_offset = (uint64_t)22500 * 2048 + (uint64_t)stored_gap * 2352;
        TEST(track->file_offset == expected_offset);
    }

    return status;
}

bool test_nonmonotonic_times()
{
    bool status = true;

    // Test case: Track times that go backwards (malformed CUE)
    // This should not cause underflow at line 157
    const char *cue_sheet = R"(
FILE "test.bin" BINARY
  TRACK 01 AUDIO
    INDEX 01 10:00:00
  TRACK 02 AUDIO
    INDEX 01 05:00:00
  TRACK 03 AUDIO
    INDEX 01 15:00:00
    )";

    CUEParser parser(cue_sheet);
    COMMENT("test_nonmonotonic_times()");
    COMMENT("Test TRACK 01 (normal)");
    const CUETrackInfo *track = parser.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(track->track_number == 1);
        TEST(track->file_offset == 0);
        // 10:00:00 = 10*60*75 = 45000 frames
        TEST(track->data_start == 45000);
    }

    COMMENT("Test TRACK 02 (goes backwards - should not underflow)");
    track = parser.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(track->track_number == 2);
        // 05:00:00 = 5*60*75 = 22500 frames (earlier than track 1!)
        TEST(track->data_start == 22500);
        // File offset should not have advanced (protected by line 157 fix)
        // It should remain at 0 since track 1 started at offset 0
        TEST(track->file_offset == 0);
        // Sanity check: no overflow
        TEST(track->file_offset < 1000000000);
    }

    COMMENT("Test TRACK 03 (monotonic again)");
    track = parser.next_track();
    TEST(track != NULL);
    if (track)
    {
        TEST(track->track_number == 3);
        // 15:00:00 = 15*60*75 = 67500 frames
        TEST(track->data_start == 67500);
        // File offset should advance from track 2's position
        // Since track 2 didn't advance, it should be at track 1 position + (67500 - 22500) * 2352
        TEST(track->file_offset < 1000000000); // Sanity check
    }

    return status;
}

bool test_multifile_edgecases()
{
    bool status = true;

    COMMENT("test_multifile_edgecases()");
    COMMENT("Test multi-file with file size edge cases");

    // This test verifies the line 85 fix doesn't crash
    // We can't easily test the exact scenario without mocking file sizes,
    // but we can verify the parser handles multi-file CUEs without overflow
    const char *cue_sheet = R"(
FILE "track1.bin" BINARY
  TRACK 01 MODE1/2352
    INDEX 01 00:00:00
FILE "track2.bin" BINARY
  TRACK 02 AUDIO
    INDEX 01 00:00:00
FILE "track3.bin" BINARY
  TRACK 03 AUDIO
    INDEX 01 00:00:00
    )";

    CUEParser parser(cue_sheet);

    // Parse with various file sizes (including 0)
    const CUETrackInfo *track = parser.next_track(0);
    TEST(track != NULL);
    if (track)
    {
        TEST(track->track_number == 1);
        TEST(track->file_index == 1);
        TEST(strcmp(track->filename, "track1.bin") == 0);
    }

    track = parser.next_track(0); // Zero file size
    TEST(track != NULL);
    if (track)
    {
        TEST(track->track_number == 2);
        TEST(track->file_index == 2);
        TEST(strcmp(track->filename, "track2.bin") == 0);
        // Should not crash or overflow with zero prev_file_size
    }

    track = parser.next_track(100); // Small file size
    TEST(track != NULL);
    if (track)
    {
        TEST(track->track_number == 3);
        TEST(track->file_index == 3);
        TEST(strcmp(track->filename, "track3.bin") == 0);
    }

    return status;
}

int main()
{
    if (test_basics() && test_datatracks() && test_datatrackpregap() && test_multifile() && test_dot_slash_removal() && test_long_filename() && test_pregap_with_index00() && test_nonmonotonic_times() && test_multifile_edgecases())
    {
        return 0;
    }
    else
    {
        printf("Some tests failed\n");
        return 1;
    }
}
