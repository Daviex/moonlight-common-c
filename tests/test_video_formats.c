#include "VideoFormats.h"
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); return 1; } } while (0)

int main(void) {
    const char* mpeg = "a=rtpmap:98 MPV/90000\r\n";
    const char* h263 = "a=rtpmap:98 H263-1998/90000\r\n";
    const char* amaterasu = "v=0\r\ns=Amaterasu\r\na=rtpmap:98 AV1/90000\r\n";
    bool mismatch = false;

    // Serverinfo reuses the same bits. Decoder flags and RTP format selection must remain distinct.
    CHECK(!(VIDEO_FORMAT_MASK_PYROWAVE & (VIDEO_FORMAT_MASK_MPEG2 | VIDEO_FORMAT_MASK_H263P)));
    CHECK(chooseVideoFormat(VIDEO_FORMAT_MPEG2 | VIDEO_FORMAT_PYROWAVE, SCM_MPEG2, mpeg, "", &mismatch) == VIDEO_FORMAT_MPEG2);
    CHECK(chooseVideoFormat(VIDEO_FORMAT_H263P | VIDEO_FORMAT_PYROWAVE, SCM_H263P | SCM_MPEG2, h263, "", &mismatch) == VIDEO_FORMAT_H263P);
    CHECK(chooseVideoFormat(VIDEO_FORMAT_H264 | VIDEO_FORMAT_PYROWAVE, SCM_H264 | SCM_MPEG2, mpeg, "", &mismatch) == VIDEO_FORMAT_H264);
    CHECK(chooseVideoFormat(VIDEO_FORMAT_PYROWAVE, SCM_MPEG2, mpeg, "", &mismatch) == 0);
    CHECK(chooseVideoFormat(VIDEO_FORMAT_PYROWAVE, SCM_PYROWAVE, "s=Sunshine\r\n", "", &mismatch) == VIDEO_FORMAT_PYROWAVE);
    CHECK(chooseVideoFormat(VIDEO_FORMAT_PYROWAVE, SCM_PYROWAVE, amaterasu, PYROWAVE_BITSTREAM_ID, &mismatch) == VIDEO_FORMAT_PYROWAVE);
    CHECK(!mismatch);

    const int clientHdr = VIDEO_FORMAT_PYROWAVE_HDR10 | VIDEO_FORMAT_AV1_MAIN10 | VIDEO_FORMAT_H264;
    const int hostHdr = SCM_PYROWAVE | SCM_AV1_MAIN10 | SCM_H264;
    CHECK(chooseVideoFormat(clientHdr, hostHdr, amaterasu, "other", &mismatch) == VIDEO_FORMAT_AV1_MAIN10);
    CHECK(mismatch);
    CHECK(chooseVideoFormat(clientHdr, SCM_PYROWAVE | SCM_H264, amaterasu, "", &mismatch) == 0);
    CHECK(!mismatch);
    CHECK(chooseVideoFormat(VIDEO_FORMAT_H264, 0, "s=GameStream", "", &mismatch) == VIDEO_FORMAT_H264);
    CHECK(getVideoBitStreamFormat(VIDEO_FORMAT_MPEG2) == 3 && getVideoBitStreamFormat(VIDEO_FORMAT_PYROWAVE) == 3);
    CHECK(getVideoBitStreamFormat(VIDEO_FORMAT_H263P) == 4);
    return 0;
}
