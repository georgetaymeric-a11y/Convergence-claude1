#!/usr/bin/env python3

import sys, glob
import numpy as np
import scipy.optimize

def get_data_at_pressure(data, pressure, pressure_col):
    return data[np.where(np.logical_and(data[:,pressure_col]>pressure*0.99, data[:,pressure_col]<pressure*1.01))]

def gaussian(x, x0, sigma, k):
    return k/(sigma*np.sqrt(2*np.pi))*np.exp(-0.5*((x-x0)/sigma)**2)

def extract_mode(values, bin_width, min_value, max_value):
    hist, bins = np.histogram(values, np.arange(min_value, max_value, bin_width), (min_value, max_value))
    x0_guess = np.mean(values[np.where(np.logical_and(values>min_value, values<max_value))])
    sigma_guess = 1
    k_guess = np.max(hist)
    popt, pcov = scipy.optimize.curve_fit(gaussian, bins[:-1], hist, p0=[x0_guess, sigma_guess, k_guess])
    perr = np.sqrt(np.diag(pcov))
    return popt[0], perr[0], popt[1], perr[1]

args = ["pressure", "pressure_col", "voltage_column", "bin_width", "min_value", "max_value", "filename_list"]
if len(sys.argv)<len(args) + 1:
    print("usage: %s %s"%(sys.argv[0], " ".join(args)))
    exit(1)

pressure = float(sys.argv[1])
pressure_column = int(sys.argv[2]) - 1
column = int(sys.argv[3]) - 1
bin_width = float(sys.argv[4])
min_value = float(sys.argv[5])
max_value = float(sys.argv[6])
files = sum(map(glob.glob, sys.argv[7:]),[])

for filename in files:
    data = np.genfromtxt(filename, delimiter="\t")
    values = get_data_at_pressure(data, pressure, pressure_column)[:, column]
    v, dv, stdev, dstdev = extract_mode(values, bin_width, min_value, max_value)
    print("%s\t%.3e\t%.0e\t%.3e\t%.0e"%(filename, v, dv, stdev, dstdev))
