#include <myyuv_yuv.hpp>
#include <myyuv_bmp.hpp>

#include <stdexcept>
#include <vector>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/numpy.h>

std::vector<uint8_t> getYUVData(const myyuv::YUV& yuv) {
  if (yuv.isCompressed()) {
    throw std::runtime_error("YUV image must be decompressed");
  }
  std::vector<uint8_t> data(yuv.header.data_size);
  std::copy(yuv.data, yuv.data + yuv.header.data_size, data.data());
  return data;
}

std::vector<uint8_t> getBMPData(const myyuv::BMP& bmp) {
  size_t sz = bmp.imageSize();
  std::vector<uint8_t> data(sz);
  std::copy(bmp.data, bmp.data + sz, data.data());
  return data;
}

uint32_t getBMPChannels(const myyuv::BMP& bmp) {
  return bmp.header.bit_count / 8;
}

namespace py = pybind11;

py::array_t<uint8_t> getYUVDataNP(const myyuv::YUV& yuv) {
  if (yuv.isCompressed()) {
    throw std::runtime_error("YUV image must be decompressed");
  }
  const auto planes = yuv.getYUVPlanes();
  const auto resolution_fraction = yuv.getResolutionFraction();
  uint32_t width = yuv.getWidth();
  uint32_t height = yuv.getHeight();
  assert(planes[3] == nullptr);
  assert(width * height + width * height / resolution_fraction[0] / resolution_fraction[1] * 2 == yuv.header.data_size);
  py::array_t<uint8_t> data = py::array_t<uint8_t>({
    height + height / resolution_fraction[1], width
  });
  //py::array_t<uint8_t> data = py::array_t<uint8_t>(yuv.header.data_size);
  py::buffer_info data_info = data.request();
  uint8_t* ptr = (uint8_t*)data_info.ptr;
  std::copy(yuv.data, yuv.data + yuv.header.data_size, ptr);
  return data;
}

py::array_t<uint8_t> getBMPImageNP(const myyuv::BMP& bmp) {
  size_t sz = bmp.imageSize();
  uint8_t* bmp_data = bmp.colorData();
  py::array_t<uint8_t> data = py::array_t<uint8_t>({bmp.trueHeight(), bmp.trueWidth(), getBMPChannels(bmp)});
  py::buffer_info data_info = data.request();
  uint8_t* ptr = (uint8_t*)data_info.ptr;
  std::copy(bmp_data, bmp_data + sz, ptr);
  delete[] bmp_data;
  return data;
}

py::array_t<uint8_t> getBMPImageFlippedNP(const myyuv::BMP& bmp) {
  size_t sz = bmp.imageSize();
  uint8_t* bmp_data_flipped = bmp.colorDataFlipped();
  py::array_t<uint8_t> data = py::array_t<uint8_t>({bmp.trueHeight(), bmp.trueWidth(), getBMPChannels(bmp)});
  py::buffer_info data_info = data.request();
  uint8_t* ptr = (uint8_t*)data_info.ptr;
  std::copy(bmp_data_flipped, bmp_data_flipped + sz, ptr);
  delete[] bmp_data_flipped;
  return data;
}

myyuv::YUV compressDCT(const myyuv::YUV& yuv, const py::array_t<uint8_t>& args) {
  py::buffer_info args_info = args.request();
  if (args_info.shape.size() != 1) {
    throw std::runtime_error("Shape size of args must be 1");
  }
  return yuv.compress(myyuv::YUV::Compressions::DCT, args_info.ptr, args_info.shape[0]);
}

py::array_t<uint8_t> YUVToRGBADataNP(const myyuv::YUV& yuv) {
  if (yuv.isCompressed()) {
    throw std::runtime_error("YUV image must be decompressed");
  }
  const auto planes = yuv.getYUVPlanes();
  const auto resolution_fraction = yuv.getResolutionFraction();
  uint32_t width = yuv.getWidth();
  uint32_t height = yuv.getHeight();
  assert(planes[3] == nullptr);
  assert(planes[0] != nullptr);
  assert(planes[1] != nullptr);
  assert(planes[2] != nullptr);
  assert(width * height + width * height / resolution_fraction[0] / resolution_fraction[1] * 2 == yuv.header.data_size);

  py::array_t<uint8_t> data = py::array_t<uint8_t>({
    height, width, static_cast<uint32_t>(4)
  });
  py::buffer_info data_info = data.request();
  uint8_t* ptr = (uint8_t*)data_info.ptr;
  const uint32_t width_subsampled = width / resolution_fraction[0];
  for (uint32_t j = 0; j < height; j++) {
    for (uint32_t i = 0; i < width; i++) {
      const float Y = planes[0][j * width + i];
      float U = planes[1][(j / resolution_fraction[1]) * width_subsampled + i / resolution_fraction[0]];
      float V = planes[2][(j / resolution_fraction[1]) * width_subsampled + i / resolution_fraction[0]];
      U -= 128.0f;
      V -= 128.0f;
      const float R = std::clamp(Y + 1.403f * V, 0.0f, 255.0f);
      const float G = std::clamp(Y - 0.714f * V - 0.344f * U, 0.0f, 255.0f);
      const float B = std::clamp(Y + 1.773f * U, 0.0f, 255.0f);
      ptr[(j * width + i) * 4 + 0] = R;
      ptr[(j * width + i) * 4 + 1] = G;
      ptr[(j * width + i) * 4 + 2] = B;
      ptr[(j * width + i) * 4 + 3] = 255;
    }
  }
  return data;
}

uint32_t getYUVFileSize(const myyuv::YUV& yuv) {
  uint32_t res = yuv.header.data_size + sizeof(yuv.header);
  if (yuv.compression_params != nullptr) {
    res += yuv.header.compression_params_size;
  }
  return res;
}

PYBIND11_MODULE(myyuv_py, m) {
  m.def("getYUVData", &getYUVData);
  m.def("getBMBData", &getBMPData);
  m.def("getBMPChannels", &getBMPChannels);
  m.def("getYUVDataNP", &getYUVDataNP);
  m.def("getBMPImageNP", &getBMPImageNP);
  m.def("getBMPImageFlippedNP", &getBMPImageFlippedNP);
  m.def("compressDCT", &compressDCT);
  m.def("YUVToRGBADataNP", &YUVToRGBADataNP);
  m.def("getYUVFileSize", &getYUVFileSize);
  py::class_<myyuv::YUV> yuv(m, "YUV");
  yuv
    .def(py::init<>())
    .def("load", py::overload_cast<const myyuv::BMP&, myyuv::YUV::FourccFormat>(&myyuv::YUV::load))
    .def("load", py::overload_cast<const std::string&>(&myyuv::YUV::load))
    .def("dump", &myyuv::YUV::dump)
    .def("getWidth", &myyuv::YUV::getWidth)
    .def("getHeight", &myyuv::YUV::getHeight)
    .def("decompress", &myyuv::YUV::decompress)
    .def("isCompressed", &myyuv::YUV::isCompressed)
    .def("getDataSize", &myyuv::YUV::getDataSize);
  py::class_<myyuv::BMP> bmp(m, "BMP");
  bmp
    .def(py::init<>())
    .def("load", &myyuv::BMP::load)
    .def("trueWidth", &myyuv::BMP::trueWidth)
    .def("trueHeight", &myyuv::BMP::trueHeight);
}
