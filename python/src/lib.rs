use std::sync::{Mutex, MutexGuard};

use pyo3::exceptions::{PyOverflowError, PyTypeError, PyValueError};
use pyo3::prelude::*;
use pyo3::types::{PyByteArray, PyBytes};

/// Changes the speed, pitch and volume of speech while keeping it intelligible.
#[pyclass(name = "SonicStream", module = "libsonic")]
struct PySonicStream {
    inner: Mutex<sonic::SonicStream>,
}

impl PySonicStream {
    fn stream(&self) -> MutexGuard<'_, sonic::SonicStream> {
        self.inner.lock().unwrap_or_else(|e| e.into_inner())
    }
}

fn to_u32(value: &Bound<'_, PyAny>, name: &str) -> PyResult<u32> {
    value.extract::<u32>().map_err(|e| {
        if e.is_instance_of::<PyOverflowError>(value.py()) {
            PyValueError::new_err(format!("{name} out of range: {value}"))
        } else {
            e
        }
    })
}

fn to_samples(samples: &Bound<'_, PyAny>) -> PyResult<Vec<f32>> {
    if samples.is_instance_of::<PyBytes>() || samples.is_instance_of::<PyByteArray>() {
        return Err(PyTypeError::new_err(
            "samples must be a sequence of floats, not bytes",
        ));
    }
    samples.extract()
}

#[pymethods]
impl PySonicStream {
    /// Raises `ValueError` when the sample rate or channel count is out of range.
    #[new]
    fn new(sample_rate: &Bound<'_, PyAny>, channels: &Bound<'_, PyAny>) -> PyResult<Self> {
        let inner = sonic::SonicStream::new(
            to_u32(sample_rate, "sample_rate")?,
            to_u32(channels, "channels")?,
        )
        .map_err(|e| PyValueError::new_err(e.to_string()))?;
        Ok(Self {
            inner: Mutex::new(inner),
        })
    }

    fn set_speed(&self, py: Python<'_>, speed: f32) {
        py.detach(|| self.stream().set_speed(speed));
    }

    fn set_pitch(&self, py: Python<'_>, pitch: f32) {
        py.detach(|| self.stream().set_pitch(pitch));
    }

    fn set_volume(&self, py: Python<'_>, volume: f32) {
        py.detach(|| self.stream().set_volume(volume));
    }

    /// Buffers interleaved samples in `[-1, 1]`; a trailing partial frame is dropped.
    /// Raises `TypeError` for `bytes` and `bytearray`.
    fn write(&self, py: Python<'_>, samples: &Bound<'_, PyAny>) -> PyResult<()> {
        let samples = to_samples(samples)?;
        py.detach(|| self.stream().write_f32(&samples));
        Ok(())
    }

    /// Forces output from whatever is buffered.
    fn flush(&self, py: Python<'_>) {
        py.detach(|| self.stream().flush());
    }

    fn available_frames(&self, py: Python<'_>) -> usize {
        py.detach(|| self.stream().available_frames())
    }

    /// Returns up to `max_frames` frames of interleaved samples.
    /// Raises `ValueError` when `max_frames` is outside `0..=u32::MAX`.
    fn read(&self, py: Python<'_>, max_frames: &Bound<'_, PyAny>) -> PyResult<Vec<f32>> {
        let max_frames = to_u32(max_frames, "max_frames")? as usize;
        Ok(py.detach(|| self.stream().read_f32(max_frames)))
    }
}

#[pymodule]
fn libsonic(m: &Bound<'_, PyModule>) -> PyResult<()> {
    m.add_class::<PySonicStream>()?;
    Ok(())
}
