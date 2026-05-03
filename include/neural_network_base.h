#pragma once

#include <SD.h>
#include <vector>

class NeuralNetworkBase {
protected:
    String path;
    float* image_data;
    std::vector<float> outputs;

    NeuralNetworkBase(float* image_data, String params_path, int output_size);
    bool load_tensor(File& file, std::vector<float>& tensor);
    bool begin_weight_session(File& file);
    void end_weight_session(File& file);
    void load_input(std::vector<float>& input) const;
    void conv2d_same(
        const std::vector<float>& input,
        int in_channels,
        int height,
        int width,
        const std::vector<float>& weights,
        const std::vector<float>& bias,
        int out_channels,
        std::vector<float>& output) const;
    void max_pool2d_2x2(
        const std::vector<float>& input,
        int channels,
        int input_height,
        int input_width,
        std::vector<float>& output) const;
    void linear(
        const std::vector<float>& input,
        const std::vector<float>& weights,
        const std::vector<float>& bias,
        int out_features,
        std::vector<float>& output) const;
    void relu_inplace(std::vector<float>& values) const;
    virtual const char* model_name() const = 0;

public:
    virtual ~NeuralNetworkBase() = default;

    virtual bool load_weights() = 0;
    virtual void forward() = 0;
    int get_prediction() const;
    void get_outputs() const;
};
