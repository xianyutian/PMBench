import numpy as np

# epsilon=1.75
def get_LLL_and_HLL(x, y, epsilon=30, delta=225):
    # return Light-Load Latency & Heavy-Load Latency
    x = np.asarray(x)
    y = np.asarray(y)    # 统一格式

    x_max_80 = x.max()*0.8

    delta_x = np.diff(x)
    delta_y = np.diff(y)

    ratios = abs(delta_y / delta_x)   # 梯度

    lll_indices = np.where((ratios < epsilon) & (x[1:] < x_max_80))[0] + 1   # 相减后diff长度-1
    hll_indices = np.where((ratios > delta) & (x[1:] > x_max_80))[0]         # 注意这里不用+1
    
    # print('################ metric calculate ##################')
    # print(delta_x)
    # print(delta_y)
    # print('ratios: ', ratios)
    # print('indices')
    # print(lll_indices)
    # print(hll_indices)

    lll_values = y[lll_indices]
    hll_values = y[hll_indices]
    # print("values")
    # print(lll_values)
    # print(hll_values)

    light_load_latency = np.nan
    heavy_load_latency = np.nan
    heavy_load_latency_index = np.nan

    if lll_values.size != 0:
        light_load_latency = np.median(lll_values)
    if hll_values.size != 0:
        heavy_load_latency = np.min(hll_values)
        heavy_load_latency_index = hll_indices[np.argmin(hll_values)]

    # print('light_load_latency: ', light_load_latency)
    # print('heavy_load_latency: ', heavy_load_latency)
    return light_load_latency, heavy_load_latency, heavy_load_latency_index
