#include "neural_network_base.h"

#include "bsp.h"

#include <cmath>

NeuralNetworkBase::NeuralNetworkBase(float* image_data, String params_path, int output_size)
    : path(params_path),
      image_data(image_data),
      outputs(output_size, 0.0f) {}

bool NeuralNetworkBase::begin_weight_session(File& file) {
    if (!bsp::beginStorageSession()) {
        return false;
    }

    file = SD.open(path, FILE_READ);
    if (!file) {
        Serial.printf("ERROR: Cannot open %s weights file: %s\n", model_name(), path.c_str());
        bsp::endStorageSession();
        return false;
    }

    return true;
}

void NeuralNetworkBase::end_weight_session(File& file) {
    if (file) {
        file.close();
    }
    bsp::endStorageSession();
}

bool NeuralNetworkBase::load_tensor(File& file, std::vector<float>& tensor) {
    const size_t bytes_to_read = tensor.size() * sizeof(float);
    if (bytes_to_read == 0) {
        return true;
    }

    const size_t bytes_read = file.read(reinterpret_cast<uint8_t*>(tensor.data()), bytes_to_read);
    if (bytes_read != bytes_to_read) {
        Serial.printf(
            "ERROR: Incomplete tensor read for %s (%u of %u bytes)\n",
            model_name(),
            static_cast<unsigned>(bytes_read),
            static_cast<unsigned>(bytes_to_read));
        return false;
    }

    return true;
}

void NeuralNetworkBase::load_input(std::vector<float>& input) const {
    for (size_t i = 0; i < input.size(); ++i) {
        input[i] = image_data[i + 1];
    }
}

void NeuralNetworkBase::conv2d_same(
    const std::vector<float>& input,
    int in_channels,
    int height,
    int width,
    const std::vector<float>& weights,
    const std::vector<float>& bias,
    int out_channels,
    std::vector<float>& output) const {
    output.assign(out_channels * height * width, 0.0f);

    for (int oc = 0; oc < out_channels; ++oc) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                float sum = bias[oc];

                for (int ic = 0; ic < in_channels; ++ic) {
                    for (int ky = 0; ky < 3; ++ky) {
                        for (int kx = 0; kx < 3; ++kx) {
                            const int in_y = y + ky - 1;
                            const int in_x = x + kx - 1;
                            if (in_y < 0 || in_y >= height || in_x < 0 || in_x >= width) {
                                continue;
                            }

                            const int input_index = (ic * height + in_y) * width + in_x;
                            const int weight_index = (((oc * in_channels + ic) * 3 + ky) * 3) + kx;
                            sum += input[input_index] * weights[weight_index];
                        }
                    }
                }

                output[(oc * height + y) * width + x] = sum;
            }
        }
    }
}

void NeuralNetworkBase::max_pool2d_2x2(
    const std::vector<float>& input,
    int channels,
    int input_height,
    int input_width,
    std::vector<float>& output) const {
    const int output_height = input_height / 2;
    const int output_width = input_width / 2;
    output.assign(channels * output_height * output_width, 0.0f);

    for (int c = 0; c < channels; ++c) {
        for (int y = 0; y < output_height; ++y) {
            for (int x = 0; x < output_width; ++x) {
                float max_value = input[(c * input_height + (y * 2)) * input_width + (x * 2)];

                for (int ky = 0; ky < 2; ++ky) {
                    for (int kx = 0; kx < 2; ++kx) {
                        const int input_index = (c * input_height + (y * 2 + ky)) * input_width + (x * 2 + kx);
                        if (input[input_index] > max_value) {
                            max_value = input[input_index];
                        }
                    }
                }

                output[(c * output_height + y) * output_width + x] = max_value;
            }
        }
    }
}

void NeuralNetworkBase::linear(
    const std::vector<float>& input,
    const std::vector<float>& weights,
    const std::vector<float>& bias,
    int out_features,
    std::vector<float>& output) const {
    const int in_features = static_cast<int>(input.size());
    output.assign(out_features, 0.0f);

    for (int out_idx = 0; out_idx < out_features; ++out_idx) {
        float sum = bias[out_idx];
        const int weight_row_offset = out_idx * in_features;
        for (int in_idx = 0; in_idx < in_features; ++in_idx) {
            sum += input[in_idx] * weights[weight_row_offset + in_idx];
        }
        output[out_idx] = sum;
    }
}

void NeuralNetworkBase::relu_inplace(std::vector<float>& values) const {
    for (float& value : values) {
        if (value < 0.0f) {
            value = 0.0f;
        }
    }
}

int NeuralNetworkBase::get_prediction() const {
    int prediction = 0;
    for (size_t i = 1; i < outputs.size(); ++i) {
        if (outputs[i] > outputs[prediction]) {
            prediction = i;
        }
    }
    return prediction;
}

void NeuralNetworkBase::get_outputs() const {
    Serial.printf("%s outputs:\n", model_name());
    for (float output : outputs) {
        Serial.println(output, 6);
    }
}
