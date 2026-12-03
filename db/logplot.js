const columns = ["t (s)", "pFR (hPa)", "pC (hPa)", "Ar (sccm)", "O2 (sccm)", "N2 (sccm)", "omega (Hz)", "shutters",
		"DC1 I (mA)", "DC1 U (V)", "DC1 P (W)", "DC1 SP",
		"DC2 I (mA)", "DC2 U (V)", "DC2 P (W)", "DC2 SP",
		"RF1 I (mA)", "RF1 U (V)", "RF1 P (W)", "RF1 SP",
		"DC3 I (mA)", "DC3 U (V)", "DC3 P (W)", "DC3 SP",
		"DC4 I (mA)", "DC4 U (V)", "DC4 P (W)", "DC4 SP",
		"pDC I (mA)", "pDC U (V)", "pDC P (W)", "pDC SP",
		"T (K)"];
const colors = ["#1f77b4", "#ff7f0e", "#2ca02c", "#d62728",
		"#9467bd", "#8c564b", "#e377c2", "#7f7f7f",
		"#bcbd22", "#17becf"];
const cfg = {
	type: "scatter",
	data: {datasets: []},
	options: {
		scales: {
			x: {
				display: true,
				position: "bottom",
			},
			y: {
				display: true,
				type: "linear",
			},
		},
		borderWidth: 1,
		showLine: true,
		pointRadius: 0,
		animation: {
			duration: 0
		},
		plugins: {
			zoom: {
				pan: {
					enabled: true,
					modifierKey: "shift",
					scaleMode: "xy",
				},
				zoom: {
					scaleMode: "xy",
					drag: {
						enabled: true
					},
					wheel: {
						enabled: true
					}
				}
			}
		},
	}
};

var parseResult = null;
var figure = null;

function getDataset(logdata, columns, column_i) {
	return {
		label: columns[column_i],
		data: logdata.data.map(datum => ({x: datum[0], y: datum[column_i]})),
		borderColor: colors[column_i%colors.length],
		backgroundColor: colors[column_i%colors.length],
	};
}

function parseComplete(results) {
	parseResult = results;
	if (figure != null) {
		figure.destroy();
		figure.data.datasets = null;
	}
	figure = new Chart($("#figure")[0].getContext("2d"), cfg);
	figure.options.animation = false;
	setTimeout(updateCols, 1000);
	$("#log-viewer").css("display", "inline-block");
}

function addCol(column_i) {
	figure.data.datasets.push(getDataset(parseResult, columns, column_i));
}

function updateCol(column_i, checked) {
	if (checked) {
		addCol(column_i);
	} else {
		for (let i=0; i<figure.data.datasets.length; i++) {
			let dataset = figure.data.datasets[i];
			if (dataset.label == columns[column_i]) {
				figure.data.datasets.splice(i, 1);
			}
		}
	}
	figure.update();
}

function updateCols() {
	$("#column-list input").each((i,col) => {
		if (col.checked) addCol(col.id.slice(7));
	});
	figure.update();
}

window.onload = function () {
	let columnList = $("#column-list");
	for (let i=1; i<columns.length; i++) {
		let column = columns[i];
		let li = $("<li/>").appendTo(columnList);
		li.text(" "+column);
		$("<input/>").attr("type", "checkbox").attr("id", "column-"+i).attr("checked", column.includes(" U ")).prependTo(li);
	}
	$("#reset-zoom").click(e => { figure.resetZoom(); });
	$(document).on("change", "#column-list li input[type=checkbox]", e => {
		updateCol(e.target.id.slice(7), e.target.checked);
	});
	$(document).on("change", "input[type=checkbox]#log-y", e => {
		figure.options.scales.y.type = e.target.checked ? "logarithmic" : "linear";
		figure.update();
	});

	$(document).on("click", "span.process_name", e => {
		logplot(e.target.attributes["data-log"].value);
	});
}

function logplot(logfile) {
	if (logfile == undefined) return;
	//let logfile = "http://gre057707.intra.cea.fr/20231108153230_CABSD.log";
	//let logfile = "20231108153230_CABSD.log";
	const parseConfig = {
		download: true,
		delimiter: "\t",
		comments: "#",
		dynamicTyping: true,
		complete: parseComplete,
	};
	Papa.parse(logfile, parseConfig);
}
