import math

import pytest
from libsonic import SonicStream


def tone(frames, rate=22050):
    return [0.5 * math.sin(2 * math.pi * 200 * n / rate) for n in range(frames)]


def run(speed=1.0, pitch=1.0, volume=1.0, frames=22050):
    stream = SonicStream(22050, 1)
    stream.set_speed(speed)
    stream.set_pitch(pitch)
    stream.set_volume(volume)
    stream.write(tone(frames))
    stream.flush()
    return stream.read(stream.available_frames())


def test_faster_speed_shortens_output():
    assert len(run(2.0)) < len(run(1.0)) < len(run(0.5))


def test_output_is_within_full_scale():
    assert all(abs(s) <= 1.0001 for s in run(1.5))


def test_pitch_changes_the_output():
    assert run(pitch=1.5) != run(pitch=1.0)


def test_volume_scales_the_peak():
    quiet = max(abs(s) for s in run(volume=0.5))
    normal = max(abs(s) for s in run(volume=1.0))
    assert quiet < normal


def test_out_of_range_dimensions_raise_value_error():
    with pytest.raises(ValueError):
        SonicStream(22050, 0)
    with pytest.raises(ValueError):
        SonicStream(1, 1)


@pytest.mark.parametrize("rate, channels", [(-1, 1), (22050, -1), (2**32, 1), (2**64, 1), (22050, -(2**64))])
def test_negative_or_oversized_dimensions_raise_value_error(rate, channels):
    with pytest.raises(ValueError):
        SonicStream(rate, channels)


@pytest.mark.parametrize("frames", [-1, 2**32, 2**64, -(2**64)])
def test_out_of_range_read_raises_value_error(frames):
    with pytest.raises(ValueError):
        SonicStream(22050, 1).read(frames)


@pytest.mark.parametrize("payload", [b"abc", bytearray(b"abc")])
def test_write_rejects_bytes_like_input(payload):
    with pytest.raises(TypeError):
        SonicStream(22050, 1).write(payload)


def test_read_is_capped_at_max_frames():
    stream = SonicStream(22050, 1)
    stream.write(tone(22050))
    stream.flush()
    assert len(stream.read(100)) == 100


def test_stereo_reads_return_whole_interleaved_frames():
    stream = SonicStream(22050, 2)
    stream.write([s for s in tone(22050) for _ in range(2)])
    stream.flush()
    frames = stream.available_frames()
    assert len(stream.read(frames)) == frames * 2


def test_trailing_partial_frame_is_dropped():
    def output(samples):
        stream = SonicStream(22050, 2)
        stream.write(samples)
        stream.flush()
        return stream.read(stream.available_frames())

    whole = [s for s in tone(4000) for _ in range(2)]
    assert output(whole + [0.25]) == output(whole)


def test_flush_releases_buffered_tail():
    stream = SonicStream(22050, 1)
    stream.set_speed(1.5)
    stream.write(tone(22050))
    before = stream.available_frames()
    stream.flush()
    assert stream.available_frames() > before
