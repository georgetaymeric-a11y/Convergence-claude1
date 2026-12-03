#!/usr/bin/env python3
# -*- coding:utf-8 -*-

import xml.etree.ElementTree as ET
import glob
import re
import datetime
import math
import sys
import os

def header():
    print("<html><head>")
    print("  <meta charset='utf-8'>")
    print("  <link rel='stylesheet' href='summary.css'>")
    print("  <script src='jquery-3.7.1.min.js'></script>")
    print("  <script src='papaparse.min.js'></script>")
    print("  <script src='chart.umd.js'></script>")
    print("  <script src='chartjs-plugin-zoom.min.js'></script>")
    print("  <script src='logplot.js'></script>")
    print("</head><body>")
    print("  <div id='log-viewer'>")
    print("    <div id='log-viewer-plot'>")
    print("      <button id='reset-zoom'>Reset zoom</button>")
    print("      <input type='checkbox' id='log-y'> <span>Log y axis</span>")
    print("      <canvas id='figure'></canvas>")
    print("    </div>")
    print("    <div id='log-viewer-cols'>")
    print("      <ul id='column-list'></ul>")
    print("    </div>")
    print("  </div>");

def footer():
    print("</body></html>")

def generate_summary(logfilename, rates):
    material_re = re.compile("^ *# *material")
    log_re = re.compile("^ *# *log: ")
    slot_re = re.compile("^ *# *slot: ")
    process_re = re.compile("^ *# *process: ")
    material_comp_re = re.compile(r"([0-9]+)")

    with open(logfilename, "r") as logfile:
        lines = logfile.readlines()
    phase = None
    process = []
    stats = []
    for line in lines:
        if material_re.match(line) != None:
            phase = "getting_stats"
        elif phase == "getting_process":
            process.append(line.strip()[2:])
            if process[-1].strip() == "</process>":
                phase = None
            else:
                continue
        elif phase == "getting_stats":
            stats.append(line.strip()[1:])
        elif log_re.match(line) != None:
            log = line.split("/")[-1].strip()
        elif slot_re.match(line) != None:
            slot = line.split(": ")[-1].strip()
        elif process_re.match(line) != None:
            process_name = line.split("/")[-1].strip()
            phase = "getting_process"
    if len(lines) == 0:
        return
    
    timechain = log.split("_")[0]
    dt = datetime.datetime.strptime(timechain, "%Y%m%d%H%M%S")
    d = dt.strftime('%d/%m/%Y')
    t = dt.strftime('%H:%M:%S')
    process_name = log.split("_", maxsplit=1)[1].split(".")[0]
    process_tree = ET.fromstring("".join(process))

    print(f"<div class='process'>")
    #print(f"<span class='log-file' hidden>{log}</span>")
    print(f"<span class='date'>{d}</span>")
    print(f"<span class='time'>{t}</span>")
    print(f"<span class='process_name' data-log='{log}'>{process_name}</span>")
    print(f"<span class='layers'>")
    layers = []
    loops = []
    for item_i in range(len(process_tree)):
        item = process_tree[item_i]
        # only treat layer items 
        if item.tag == "layer":
            layer = {"item": item_i+1}
            for prop in item:
                #compatibility with previous syntax
                if prop.tag == "time":
                    prop.tag = "time_freq"
                if prop.tag == "sh_rotation_freq":
                    prop.tag = "freq_sh"
                #end compatibility
                layer[prop.tag] = prop.text
            layers.append(layer)
        if item.tag == "go":
            loop = {"item": item_i+1}
            for prop in item:
                if prop.tag == "to":
                    loop["to"] = int(prop.text)
                if prop.tag == "times":
                    loop["times"] = int(prop.text)
            loops.append(loop)

    cosputt_i = 1
    for i in range(len(layers)):
        layer = layers[i]

        regvalues = ["undef"] * 6
        materials = ["undef"] * 6
        if "current" in layer:
            i = ["DC1", "DC2", "RF1", "DC3", "DC4", "pDC"].index(layer["power_supply"])
            regvalues[i] = layer["current"]
            materials[i] = layer["material"]
        else:
            for i in range(6):
                regvalues[i] = layer["ps%d_regvalue"%(i+1)]
                materials[i] = layer["ps%d_material"%(i+1)]
        flows = {"Ar": 0, "O2": 0, "N2": 0}
        if "gas" in layer:
            flows["Ar"] = layer["flow"]
        else:
            for gas in ["Ar", "O2", "N2"]:
                flow = layer["flow_%s"%(gas)]
                if flow == "undef" or float(flow) < 0:
                    flow = 0
                flows[gas] = flow

        layer_nb = 0
        for ps_i in range(6):
            regvalue = regvalues[ps_i]
            material = materials[ps_i]

            if "undef" in [regvalue, material]: continue

            try:
                rate_entry = find_rate(rates, material, {"date": d, "pressure": layer["pressure"], "current": regvalue, "flow_Ar": flows["Ar"], "flow_O2": flows["O2"], "flow_N2": flows["N2"]})
                if rate_entry != None:
                    rate = rate_entry["rate"]
                else:
                    rate = None
            except Exception as e:
                material = "invalid"
                rate_entry = None
                rate = None

            print("<div class='layer centered'>")
            print("<div class='%s centered stack'>"%(material))
            if material == "invalid":
                material = "<span style='color:red'>invalid</span>"
            print("<div class='material'>%s</div>"%(material_comp_re.sub(r"<sub>\1</sub>", material)))
            print("<span class='freq'>")
            if all([a in layer and layer[a] != "undef" for a in ["time_freq", "freq_sh"]]):
                if rate != None:
                    print("%.3g Å"%(float(layer["time_freq"]) * float(rate)))
                    if layer_nb == 0:
                        print(" / ")
                if layer_nb == 0:
                    print("%s s @ %s Hz"%(layer["time_freq"], layer["freq_sh"]))
            print("</span>")

            print("<span class='angle'>")
            if all([a in layer and layer[a] != "undef" for a in ["time_angle", "angle_sh"]]):
                if rate != None:
                    print("%.3g Å"%(float(layer["time_angle"]) * float(rate)))
                    if layer_nb == 0:
                        print(" / ")
                if layer_nb == 0:
                    print("%s s @ %s º"%(layer["time_angle"], layer["angle_sh"]))
            print("</span>")
            print("</div>")

            print("<div class='centered stack'>")
            print("<span class='current'>%d mA</span>"%(round(float(regvalue))))
            print("<span class='pressure'>")
            if layer_nb == 0:
                p = float(layer["pressure"])
                p_e = int(math.floor(math.log10(abs(p)))) if p != 0 else 0
                p_m = p/10**p_e
                print("%.1f × 10<sup>%d</sup> hPa"%(p_m, p_e))
            print("</span>")
            print("</div>")
            if layer_nb == 0:
                for j in range(len(loops)):
                    loop = loops[j]
                    if loop["to"] == layer["item"]:
                        print("<div class='loop'>s#%d × %d</div>"%(j+1, loop["times"]+1))
                    if loop["item"] == layer["item"]+1:
                        print("<div class='loop'>e#%d × %d</div>"%(j+1, loop["times"]+1))
            if len([1 for regvalue in regvalues if regvalue != "undef"]) > 1:
                print("<div class='cosputt'>c#%d</div>"%(cosputt_i))
            print("</div>")
            layer_nb += 1
        if len([1 for regvalue in regvalues if regvalue != "undef"]) > 1:
            cosputt_i += 1
    print("</span>")
    print("</div>")


def read_rates(filename):
    with open(filename, "r") as f:
        line = "#"
        rates = []
        while len(line) != 0:
            if line[0] != "#":
                rates.append(line)
            line = f.readline().strip()
    rates_split = [rate.split("\t") for rate in rates]
    rates_dict = {}
    for rate in rates_split:
        date = datetime.datetime.strptime(rate[0], "%Y/%m/%d")
        mat = rate[1]
        source = rate[2]
        power = rate[3]
        p = rate[4]
        current = rate[5]
        gas = rate[6]
        flow_Ar = rate[7]
        flow_O2 = 0
        flow_N2 = 0
        actual_rate = rate[8]
        rate_entry = {"date": date, "power_supply": source, "power": power, "pressure": p, "current": current, "flow_Ar": flow_Ar, "flow_O2": flow_O2, "flow_N2": flow_N2, "rate": actual_rate}
        if mat not in rates_dict:
            rates_dict[mat] = []
        rates_dict[mat].append(rate_entry)
    return rates_dict

def find_rate(rates, material, request):
    if material not in rates:
        raise Exception("material %s not present in rates database"%(material))
    req_date = datetime.datetime.strptime(request.pop("date"), "%d/%m/%Y")
    # find rates matching request
    found_rates = []
    for rate in rates[material]:
        found = True
        for item in request:
            if str(request[item]) != str(rate[item]):
                found = False
                break
            try:
                if float(request[item]) != float(rate[item]):
                    found = False
                    break
            except:
                pass
        if found:
            found_rates.append(rate)
    if len(found_rates) == 0:
        return None
    # find the latest rate preceding the date on request
    found_rate = None
    for rate in found_rates:
        if rate["date"] < req_date:
            if found_rate == None or rate["date"] > found_rate["date"]:
                found_rate = rate
    return found_rate

if __name__=="__main__":

    if len(sys.argv) < 2:
        print("usage: %s filename")
        exit(1)

    filename = sys.argv[1]
    filename_tmp = filename + ".tmp"
    output = open(filename_tmp, "w")
    sys.stdout = output

    rates = read_rates("/home/spintec-depot/share/Convergence/sputtering_rates.tsv")

    header()

    for logfile in sorted(glob.glob("/home/spintec-depot/share/Convergence/log/*.log")):
        generate_summary(logfile, rates)

    footer()

    sys.stdout = sys.__stdout__
    output.close()

    os.rename(filename_tmp, filename)
