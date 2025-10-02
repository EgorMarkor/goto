import pandas as pd
from typing import List, Tuple, Optional, Iterable, Union, Dict
from copy import deepcopy
from scipy.signal import savgol_filter

def sav_gol_filter(data: pd.Series, window_length: int = 10, poly_order: int = 5) -> pd.Series:
    return pd.Series(savgol_filter(data, window_length, poly_order,
                                   deriv=2, delta=1.0, axis=-1, mode='nearest', cval=0.0))
                                   
def low_pass_outliers_filter(data: pd.DataFrame, labels: Iterable[str] = None,
                             window_size=15, outlier_coefficient=2,
                             inplace: bool = True, method: str = 'median') -> Optional[pd.DataFrame]:
    """
    The function takes a dataset of the sensor responses and replace all outliers with either a mean value of neighbours
    or a median median value of them.

    Summary of the low pass filter
    We choose a length of the sliding window and for each window with center x we calculate a median (or a mean value) M
    and a standard deviation sigma. Then, we check if |x - M| <= outlier_coefficient * sigma. According "three sigma
    rule" for a normal distribution the probability of the opposite inequality is less than 0.01, so
    if |x - M| > outlier_coefficient * sigma, we replace x by M in the time series.

    :param data: pandas dataset with responses of sensors
    :type data: DataFrame
    :param labels: names of columns containing a sensor responses to be filtered
    :type labels: iterable of strings
    :param window_size: the size of the sliding window
    :type window_size: int
    :param outlier_coefficient: a tuning parameter
    :type outlier_coefficient: float
    :param inplace: if True, dataset outliers are replaces, otherwise the function returns a new dataset with replaced outliers
    :type inplace: bool
    :param method: a method of averaging values in sliding window; can be either 'median' (by default) or 'mean'.
    :type method: str

    :rtype: DataFrame or None
    :return: if inplace is False, then the function returns a copy of the dataset with replaced outliers,
        otherwise the function returns None
    """

    if labels is None:
        labels = list(data.columns)
    if window_size >= len(data):
        window_size = max(len(data) // 2, 1)

    if inplace is True:
        data_without_outliers = data
    else:
        data_without_outliers = deepcopy(data)
    label_max_length = max(list(map(len, labels)))
    suffix = label_max_length * '_'
    for seria_name in labels:
        data_without_outliers[seria_name + suffix + "std"] =\
            data[seria_name].rolling(window=window_size, center=True, min_periods=window_size//2).std()
        if method == 'median':
            data_without_outliers[seria_name + suffix + "mean"] = \
                data[seria_name].rolling(window=window_size, center=True, min_periods=window_size//2).median()
        elif method == 'mean':
            data_without_outliers[seria_name + suffix + "mean"] = \
                data[seria_name].rolling(window=window_size, center=True, min_periods=window_size // 2).mean()
        else:
            raise ValueError('This method of averaging is unsupported')
        data_without_outliers.loc[:, [seria_name + suffix + "std", seria_name + suffix + "mean"]].\
            fillna(method="bfill", inplace=True)
        data_without_outliers.loc[:, [seria_name + suffix + "std", seria_name + suffix + "mean"]]. \
            fillna(method="ffill", inplace=True)
        data_without_outliers.loc[abs(data_without_outliers[seria_name] -
                                  data_without_outliers[seria_name + suffix + "mean"]) >=
                                  outlier_coefficient * data_without_outliers[seria_name + suffix + "std"], seria_name] = \
            data_without_outliers[seria_name + suffix + "mean"]
        data_without_outliers.drop([seria_name + suffix + "mean", seria_name + suffix + "std"], axis=1)
    if inplace is False:
        return data_without_outliers


#TODO почему-то постоянно остаётся правый выброс
def hampel_filter(data: pd.DataFrame, labels: Iterable[str] = None,
                  window_size=5, outlier_coefficient=3, inplace: bool = True) -> Optional[pd.DataFrame]:
    """
    The function takes a dataset of the sensor responses and replace all outliers with a median median value of its
    neighbours.

    Summary of the Hampel filter
    We choose a length of the sliding window and for each window with center x we calculate a median (or a mean value) M
    and a median of differences between values and median (MAP).
    Then, we check if |x - M| <= outlier_coefficietn * MAP.
    If |x - M| > outlier_coefficient * MAP, we replace x by M in the time series.

    :param data: pandas dataset with responses of sensors
    :type data: DataFrame
    :param labels: names of columns containing a sensor responses to be filtered
    :type labels: iterable of strings
    :param window_size: the size of the sliding window
    :type window_size: int
    :param outlier_coefficient: a tuning parameter
    :type outlier_coefficient: float
    :param inplace: if True, dataset outliers are replaces, otherwise the function returns a new dataset with replaced outliers
    :type inplace: bool

    :rtype: DataFrame or None
    :return: if inplace is False, then the function returns a copy of the dataset with replaced outliers,
        otherwise the function returns None
    """

    if labels is None:
        labels = list(data.columns)
    if window_size >= len(data):
        window_size = max(len(data) // 2, 1)

    if inplace is True:
        data_without_outliers = data
    else:
        data_without_outliers = deepcopy(data)
    label_max_length = max(list(map(len, labels)))
    suffix = label_max_length * '_'
    for seria_name in labels:
        data_without_outliers[seria_name + suffix + "mean"] = \
            data[seria_name].rolling(window=window_size, center=True, min_periods=window_size//2).median()
        data_without_outliers[seria_name + suffix + "mean"].fillna(method="bfill", inplace=True)
        data_without_outliers[seria_name + suffix + "mean"].fillna(method="ffill", inplace=True)

        data_without_outliers[seria_name + suffix + "mad"] = \
            (data[seria_name] - data_without_outliers[seria_name + suffix + "mean"]).apply(abs).\
                rolling(window=window_size, center=True, min_periods=window_size//2).median()

        data_without_outliers[seria_name + suffix + "mad"].fillna(method="bfill", inplace=True)
        data_without_outliers[seria_name + suffix + "mad"].fillna(method="ffill", inplace=True)

        data_without_outliers.loc[
            abs(data_without_outliers[seria_name] -
                data_without_outliers[seria_name + suffix + "mean"]) >=
                outlier_coefficient * data_without_outliers[seria_name + suffix + "mad"], seria_name] = \
            data_without_outliers[seria_name + suffix + "mean"]
        data_without_outliers.drop([seria_name + suffix + "mean", seria_name + suffix + "mad"], axis=1)
    if inplace is False:
        return data_without_outliers
