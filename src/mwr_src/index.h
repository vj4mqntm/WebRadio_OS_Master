/*
 *  index.h
 *
 *  Created on: 19.12.2026
 *  Updated on: 19.12.2026
 *      Author: Vijay Hibbare
 *       Email: vijay_hibbare@yahoo.co.in
 *     Version: WebRadio OS v6.7
 *
 *  successfully tested with Chrome and Firefox
 *
 */

#ifndef INDEX_H_
#define INDEX_H_

#include "Arduino.h"

// file in raw data format for PROGMEM
//

const char index_html[] PROGMEM = R"=====(
<!DOCTYPE HTML>
<html>
<head>
    <title>WebRadio OS v6.7 — Web Interface</title>
    <meta name="generator" content="Bluefish 2.2.10" >
    <meta name="author" content="Vijay Hibbare" >
    <meta name="date" content="2026-12-14T22:00:00+0530" >
    <meta name="copyright" content="vj4mqntm">
    <meta name="keywords" content="">
    <meta name="description" content="index">
    <meta name="ROBOTS" content="NOINDEX, NOFOLLOW">
    <meta http-equiv="Content-Type" content="text/html; charset=utf-8">
    <meta http-equiv="content-style-type" content="text/css">
    <meta http-equiv="expires" content="0">

    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/jqueryui/1.12.1/jquery-ui.min.css">
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/jsgrid/1.5.3/jsgrid.min.css">
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/jsgrid/1.5.3/jsgrid-theme.min.css">
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/toastr.js/latest/css/toastr.css">
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/jstree/3.2.1/themes/default/style.min.css">

<!--   <link rel="stylesheet" href="SD/css/jstree-style.css">  -->
<!--   <link rel="stylesheet" href="SD/css/jquery-ui.css">     -->
<!--   <link rel="stylesheet" href="SD/css/jsgrid.css">        -->
<!--   <link rel="stylesheet" href="SD/css//jsgrid-theme.css"> -->

    <script src="https://cdnjs.cloudflare.com/ajax/libs/jquery/3.3.1/jquery.min.js"></script>
    <script src="https://cdnjs.cloudflare.com/ajax/libs/jsgrid/1.5.3/jsgrid.min.js"></script>
    <script src="https://cdnjs.cloudflare.com/ajax/libs/FileSaver.js/1.3.8/FileSaver.min.js"></script>
    <script src="https://cdnjs.cloudflare.com/ajax/libs/toastr.js/latest/toastr.min.js"></script>
    <script src="https://code.jquery.com/ui/1.12.0/jquery-ui.min.js"></script>
    <script src="https://cdnjs.cloudflare.com/ajax/libs/jstree/3.2.1/jstree.min.js"></script>

<!--  <script src="SD/js/jstree.js"></script>    -->
<!--  <script src="SD/js/jquery.js"></script>    -->
<!--  <script src="SD/js/jquery-ui.js"></script> -->
<!--  <script src="SD/js/jsgrid.js"></script>    -->
<!--  <script src="SD/js/FileSaver.js"></script> -->


<style>           /* WebRadio OS Dark Midnight Theme */
        html {
            font-family: "Segoe UI", system-ui, -apple-system, Roboto, sans-serif;
            height: 100%;
            font-size: 15px;
            color: #e2e8f0;
            background-color: #0b1120;
            margin: 0;
            padding: 0;
        }
        body {
            margin: 0;
            padding: 10px;
            background-color: #0b1120;
            color: #e2e8f0;
        }
        a {
            color: #38bdf8;
        }
        a:hover {
            color: #7dd3fc;
        }
        hr {
            border: 0;
            height: 1px;
            background: rgba(56, 189, 248, 0.25);
            margin: 10px 0;
        }
        #dialog {
            display: none;
        }
        #content {
            min-height: 550px;
            min-width: 725px;
            overflow: hidden;
            background-color: #111827;
            color: #e2e8f0;
            border: 1px solid #1e293b;
            border-radius: 12px;
            box-shadow: 0 8px 24px rgba(0, 0, 0, 0.45);
            margin: 0 auto;
            max-width: 1280px;
            padding: 12px;
        }
        #tab-content2, #tab-content3, #tab-content4, #tab-content5,
        #tab-content7, #tab-content8, #tab-content9 {
            display: none;
            margin: 16px;
        }
        .button_120x30 {
            min-width: 120px;
            height: 34px;
            background-color: #0284c7;
            border: 1px solid #38bdf8;
            color: #fff;
            text-align: center;
            text-decoration: none;
            font-size: 15px;
            font-weight: 600;
            cursor: pointer;
            border-radius: 6px;
            margin: 4px 2px 0 0;
            padding: 0 14px;
        }
        .button_120x30:hover {
            background-color: #0369a1;
        }
        .button_sync {
            background-color: #d97706 !important;
            border-color: #fbbf24 !important;
            color: #0f172a !important;
        }
        .button_sync:hover {
            background-color: #f59e0b !important;
        }
        .button_20x36 {
            width: 24px;
            height: 36px;
            background-color: #0d9488;
            border: none;
            color: #fff;
            text-align: center;
            text-decoration: none;
            display: inline-block;
            font-size: 16px;
            cursor: pointer;
            border-radius: 5px;
            margin: 3px 10px 0 0;
        }
        .buttonblue  { background-color: #0284c7; }
        .buttongreen { background-color: #0d9488; }
        .buttonred   { background-color: #dc2626; border-color: #f87171; }
        .sync-status-badge {
            display: inline-block;
            padding: 4px 10px;
            border-radius: 6px;
            background: rgba(56, 189, 248, 0.12);
            border: 1px solid rgba(56, 189, 248, 0.35);
            color: #fbbf24;
            font-size: 14px;
            font-weight: 600;
        }
        #label-bt-logo {
            margin-left: 4px;
            border: 2px solid #38bdf8;
            display: inline-block;
            background-image: url(SD/png/BT.png);
            width: 128px;
            height: 128px;
            margin-top: 5px;
            border-radius: 8px;
        }
        #label-bt-mode {
            margin-left: 4px;
            border: 2px solid #38bdf8;
            display: inline-block;
            width: 128px;
            height: 38px;
            margin-top: 6px;
            font-size: 18px;
            font-weight: bold;
            text-align: center;
            color: #fbbf24;
            border-radius: 6px;
            line-height: 38px;
        }
        #label-infopic {
            margin-left: 4px;
            border: 2px solid #38bdf8;
            border-radius: 8px;
            display: inline-block;
            background-image: url(SD/common/WebRadioUI.jpg);
            width: 480px;
            height: 320px;
            margin-top: 5px;
        }
        #terminal {
            height: 480px;           /* Fixed maximum height */
            overflow-y: auto;        /* Scrollbar when needed */
            background: #020617;
            color: #f8fafc;
            font-family: Consolas, "Courier New", monospace;
            padding: 12px;
            border: 1px solid #334155;
            border-radius: 8px;
            box-sizing: border-box;
            white-space: pre-wrap;
        }
        .ansi-black   { color: #64748b; }
        .ansi-red     { color: #f87171; }
        .ansi-green   { color: #4ade80; }
        .ansi-yellow  { color: #facc15; }
        .ansi-blue    { color: #60a5fa; }
        .ansi-magenta { color: #e879f9; }
        .ansi-cyan    { color: #22d3ee; }
        .ansi-white   { color: #f8fafc; }
        .ansi-brown   { color: #d97706; }
        .ansi-orange  { color: #fb923c; }
        .ansi-reset   { color: #f8fafc; }

        canvas {
            left: 0;
            margin-left: 0;
            display: inline-block;
            border: #38bdf8 solid 2px;
            border-radius: 6px;
        }
        .ui-widget-header {
            background: #0284c7 !important;
            color: #fff !important;
        }
        .ui-dialog .ui-dialog-buttonpane {
            margin-top: 0 !important;
            border-width: 0 !important;
            padding: 0 0 0 1em !important;
        }
        .ui-dialog .ui-dialog-content {
            margin-top: 0.3em !important;
            padding: 0.1em !important;
        }
        .boxstyle, .boxstyle_s, .boxstyle_m, .boxstyle_l, .boxstyle_200x36 {
            height: 36px;
            padding: 0 8px;
            background-color: #0f172a;
            color: #f8fafc;
            font-size: 15px;
            line-height: normal;
            border: 1px solid #334155;
            border-radius: 6px;
        }
        .boxstyle_s      { width: 48px; }
        .boxstyle_m      { width: 280px; }
        .boxstyle_l      { width: 500px; margin-bottom: 4px; }
        .boxstyle_200x36 { width: 200px; margin-right: 0; }
        .table_cell1     { padding-left: 5px; font-size: 15px; color: #e2e8f0; }
        .table_cell2     { padding-left: 5px; font-size: 14px; color: #cbd5e1; }
        .sdr_lbl_left    { display: inline-block; float: left; text-align: right; height: 40px; width: 100px; padding-right: 5px; }
        .sdr_lbl_right   { display: inline-block; float: left; text-align: right; height: 40px; width: 45px; padding-left: 5px; }
        .sdr_lbl_measure { display: inline-block; float: left; text-align: left; height: 40px; width: 40px; }
        #preloaded-images { display: none; }
        #BODY { display: block; }
        .filetree-container {
            position: relative;
            background-color: #f1f5f9;
            color: #0f172a;
            height: 420px !important;
            overflow: auto;
            border-radius: 6px;
            padding: 6px;
        }
        fieldset {
            border: 1px solid #334155;
            border-radius: 8px;
            padding: 12px;
        }
        legend {
            color: #38bdf8;
            font-weight: 700;
            padding: 0 8px;
        }
        .progress-bar {
            display: flex;
            flex-direction: column;
            justify-content: center;
            overflow: hidden;
            color: #fff;
            text-align: center;
            white-space: nowrap;
            background-color: #0284c7;
            transition: width;
            border-radius: 4px;
        }
        .stations-container {
            width: 100%;
            max-width: 100vw;
            overflow-x: auto;
            margin-bottom: 16px;
            border: 1px solid #334155;
            border-radius: 8px;
            background-color: #0f172a;
        }
        .stations-table {
            width: 100%;
            border-collapse: collapse;
            color: #e2e8f0;
        }
        .stations-th {
            padding: 8px 6px;
            text-align: left;
            border: 1px solid #334155;
            background-color: #1e293b;
            color: #38bdf8;
            white-space: nowrap;
            cursor: pointer;
            height: 28px;
        }
        .stations_tr { padding: 0; }
        .table-row.highlight {
            background-color: #1d4ed8 !important; /* Overrides row background on hover */
            color: #ffffff !important;
        }
        /* Context menu style */
        .context-menu {
            display: none;
            position: absolute;
            z-index: 1000;
            width: 160px;
            background-color: #1e293b;
            color: #f8fafc;
            border: 1px solid #38bdf8;
            border-radius: 6px;
            box-shadow: 0 4px 16px rgba(0, 0, 0, 0.5);
        }
        .context-menu-item {
            padding: 10px;
            cursor: pointer;
        }
        .context-menu-item:hover {
            background-color: #0284c7;
        }
        .notification1, .notification2 {
            position: fixed; /* Fixed relative to viewport */
            top: 20px;       /* Distance from top */
            right: 20px;     /* Distance from right */
            background-color: #1e293b;
            color: #fbbf24;
            border: 1px solid #38bdf8;
            padding: 14px 18px;
            border-radius: 8px;
            box-shadow: 0 4px 14px rgba(0, 0, 0, 0.45);
            display: none;
            z-index: 1000;
        }

/* -------------------------------------------------------- Main Radio Tab: Dark Card Layout ------------------------------------------------------ */
        #tab-content1 {
            --radio-text: #e2e8f0;
            --radio-border: rgba(56, 189, 248, 0.25);
            --radio-card: #1e293b;
            --radio-card-hover: #263449;
            --radio-input-bg: #0f172a;

            display: block;
            margin: 8px 0;
            box-sizing: border-box;
            width: 100%;
            padding: 12px;
            color: var(--radio-text);
            font-size: 15px;
            line-height: 1.4;
        }
        #tab-content1 *, #tab-content1 *::before, #tab-content1 *::after { box-sizing: border-box; }
        #tab-content1 .radio-grid {
            display: grid;
            grid-template-columns: repeat(2, minmax(0, 1fr));
            gap: 16px;
            width: 100%;
            max-width: 1220px;
            margin: 0 auto;
            align-items: start;
        }
        #tab-content1 .radio-card {
            min-width: 0;
            padding: 18px;
            border: 1px solid var(--radio-border);
            border-radius: 10px;
            background: var(--radio-card);
            box-shadow: 0 4px 12px rgba(0, 0, 0, 0.25);
        }
        #tab-content1 .radio-card h3 {
            display: flex;
            align-items: center;
            gap: 9px;
            margin: 0 0 14px;
            padding: 0 0 10px;
            border-bottom: 1px solid var(--radio-border);
            color: #38bdf8;
            font-size: 1.08rem;
            font-weight: 700;
        }
        #tab-content1 .radio-card h3 .radio-heading-icon { font-size: 1.15em; color: #fbbf24; }
        #tab-content1 .radio-card-wide { grid-column: 1 / -1; }
        #tab-content1 .radio-stack { display: grid; gap: 14px; }
        #tab-content1 .radio-divider { height: 1px; margin: 2px 0; border: 0; background: var(--radio-border); }
        #tab-content1 .radio-station-select {
            display: grid;
            grid-template-columns: auto minmax(0, 1fr);
            gap: 16px;
            align-items: center;
        }
        #tab-content1 .radio-nav-buttons, #tab-content1 .radio-volume-buttons {
            display: flex;
            align-items: center;
            gap: 8px;
        }
        #tab-content1 .radio-nav-buttons img,
        #tab-content1 .radio-volume-buttons img,
        #tab-content1 .radio-image-button img {
            display: block;
            width: 60px;
            height: 60px;
            object-fit: contain;
            cursor: pointer;
            user-select: none;
            -webkit-user-drag: none;
        }
        #tab-content1 select, #tab-content1 input[type="text"] {
            min-height: 38px;
            max-width: 100%;
            padding: 6px 10px;
            border: 1px solid #334155;
            border-radius: 6px;
            background: var(--radio-input-bg);
            color: #f8fafc;
            font: inherit;
        }
        #tab-content1 select:focus, #tab-content1 input[type="text"]:focus {
            outline: 2px solid #38bdf8;
            outline-offset: 2px;
        }
        #tab-content1 #preset { width: 100%; }
        #tab-content1 .radio-station-content {
            display: grid;
            grid-template-columns: minmax(130px, 210px) minmax(0, 1fr);
            gap: 20px;
            align-items: center;
        }
        #tab-content1 #div-logo {
            display: flex;
            align-items: center;
            justify-content: center;
            min-width: 0;
            min-height: 150px;
        }
        #tab-content1 #label-logo {
            border: 2px solid #38bdf8;
            border-radius: 8px;
            display: block;
            object-fit: contain;
            cursor: pointer;
            background: #0f172a;
        }
        #tab-content1 #div-tone-s { min-width: 0; }
        #tab-content1 .radio-equalizer {
            display: grid;
            grid-template-columns: 76px minmax(100px, 1fr) 58px 30px;
            gap: 10px 12px;
            column-gap: 32px;
            align-items: center;
            max-width: 570px;
            margin: 0 auto;
        }
        #tab-content1 .radio-equalizer label { white-space: nowrap; color: #cbd5e1; }
        #tab-content1 .radio-equalizer .sdr_lbl_left { text-align: right; }
        #tab-content1 .radio-equalizer .sdr_lbl_right { text-align: right; font-variant-numeric: tabular-nums; color: #fbbf24; font-weight: 600; }
        #tab-content1 .radio-equalizer .sdr_lbl_measure { text-align: left; }
        #tab-content1 .radio-equalizer .slidecontainer {
            width: 100% !important;
            min-width: 0;
            height: auto !important;
            float: none !important;
            margin: 0 0 15px;
        }
        #tab-content1 .radio-equalizer input[type="range"] {
            display: block;
            width: 100%;
            margin: 0;
            accent-color: #38bdf8;
            cursor: pointer;
        }
        #tab-content1 .radio-volume-row {
            display: grid;
            grid-template-columns: auto minmax(0, 1fr);
            gap: 16px;
            align-items: center;
        }
        #tab-content1 #cmd, #tab-content1 #station, #tab-content1 #resultstr1 {
            width: 100%;
            min-width: 0;
            min-height: 42px;
        }
        #tab-content1 .radio-input-action {
            display: grid;
            grid-template-columns: minmax(0, 1fr) 64px;
            gap: 10px;
            align-items: center;
        }
        #tab-content1 .radio-image-button { display: flex; align-items: center; justify-content: center; }
        #tab-content1 .radio-footer {
            grid-column: 1 / -1;
            padding: 12px 8px 4px;
            border-top: 1px solid var(--radio-border);
            text-align: center;
            color: #94a3b8;
        }
        @media (max-width: 760px) {
            #tab-content1 { padding: 8px; }
            #tab-content1 .radio-grid { grid-template-columns: minmax(0, 1fr); gap: 12px; }
            #tab-content1 .radio-card-wide, #tab-content1 .radio-footer { grid-column: auto; }
        }
        @media (max-width: 520px) {
            #tab-content1 .radio-card { padding: 14px; }
            #tab-content1 .radio-station-select,
            #tab-content1 .radio-station-content,
            #tab-content1 .radio-volume-row { grid-template-columns: minmax(0, 1fr); gap: 10px; }
            #tab-content1 .radio-equalizer { grid-template-columns: 66px minmax(70px, 1fr) 48px 25px; gap: 10px 7px; font-size: 0.92rem; }
        }

/* ----------------------------------------------------------------- Settings Layout -------------------------------------------------------------- */
        #tab-content6 {
            --settings-text: #e2e8f0;
            --settings-border: rgba(56, 189, 248, 0.25);
            --settings-card: #1e293b;
            --settings-card-hover: #263449;
            --settings-input-bg: #0f172a;
            --settings-radius: 10px;

            display: none;
            margin: 8px 0;
            box-sizing: border-box;
            width: 100%;
            padding: 12px;
            color: var(--settings-text);
            font-size: 15px;
            line-height: 1.4;
        }
        #tab-content6 *, #tab-content6 *::before, #tab-content6 *::after { box-sizing: border-box; }
        #tab-content6 .settings-grid {
            display: grid;
            grid-template-columns: repeat(2, minmax(0, 1fr));
            gap: 16px;
            width: 100%;
            max-width: 1220px;
            margin: 0 auto;
            align-items: start;
        }
        #tab-content6 .settings-card {
            min-width: 0;
            padding: 18px;
            border: 1px solid var(--settings-border);
            border-radius: var(--settings-radius);
            background: var(--settings-card);
            box-shadow: 0 4px 12px rgba(0, 0, 0, 0.25);
        }
        #tab-content6 .settings-card h3 {
            display: flex;
            align-items: center;
            gap: 9px;
            margin: 0 0 16px;
            padding: 0 0 10px;
            border-bottom: 1px solid var(--settings-border);
            color: #38bdf8;
            font-size: 1.08rem;
            font-weight: 700;
        }
        #tab-content6 .settings-card h3 .icon { font-size: 1.15em; color: #fbbf24; }
        #tab-content6 .settings-card-wide { grid-column: 1 / -1; }
        #tab-content6 .settings-stack { display: grid; gap: 14px; }
        #tab-content6 .settings-divider { height: 1px; margin: 2px 0; border: 0; background: var(--settings-border); }
        #tab-content6 .settings-row {
            display: flex;
            align-items: center;
            flex-wrap: wrap;
            gap: 8px 12px;
            min-height: 34px;
        }
        #tab-content6 .settings-row > label:first-child { flex: 0 0 155px; max-width: 100%; }
        #tab-content6 .settings-row .settings-control { flex: 1 1 180px; min-width: 0; }
        #tab-content6 label { color: inherit; }
        #tab-content6 input[type="text"], #tab-content6 select {
            min-height: 34px;
            max-width: 100%;
            padding: 5px 9px;
            border: 1px solid #334155;
            border-radius: 6px;
            background: var(--settings-input-bg);
            color: #f8fafc;
            font: inherit;
        }
        #tab-content6 input[type="text"]:focus, #tab-content6 select:focus, #tab-content6 button:focus-visible {
            outline: 2px solid #38bdf8;
            outline-offset: 2px;
        }
        #tab-content6 input[type="checkbox"], #tab-content6 input[type="radio"] {
            accent-color: #38bdf8;
            cursor: pointer;
        }
        #tab-content6 input[type="checkbox"] { width: 18px; height: 18px; margin: 0 3px; vertical-align: middle; }
        #tab-content6 input[type="radio"] { width: 16px; height: 16px; margin: 0 7px 0 2px; vertical-align: -2px; }
        #tab-content6 button {
            min-height: 34px;
            padding: 5px 14px;
            border: 1px solid #38bdf8;
            border-radius: 6px;
            background: #0284c7;
            color: #ffffff;
            font: inherit;
            font-weight: 600;
            cursor: pointer;
            transition: background 120ms ease;
        }
        #tab-content6 button:hover { background: #0369a1; }
        #tab-content6 .settings-short-select { width: 76px; flex: 0 0 76px; }
        #tab-content6 .settings-inline-value { display: inline-block; min-width: 20px; margin-left: 4px; font-weight: 600; color: #fbbf24; }
        #tab-content6 .settings-action-list { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 12px; }
        #tab-content6 .settings-action {
            display: flex;
            align-items: center;
            gap: 12px;
            min-width: 0;
            padding: 8px;
            border: 1px solid transparent;
            border-radius: 8px;
            color: #e2e8f0;
            text-decoration: none;
            cursor: pointer;
            transition: background 120ms ease, border-color 120ms ease;
        }
        #tab-content6 .settings-action:hover { border-color: var(--settings-border); background: var(--settings-card-hover); }
        #tab-content6 .settings-action img { display: block; flex: 0 0 60px; width: 60px; height: 60px; object-fit: contain; }
        #tab-content6 .settings-action span { font-size: 1.02rem; font-weight: 700; }
        #tab-content6 .settings-radio-list { display: grid; gap: 7px; }
        #tab-content6 .settings-radio-list label { cursor: pointer; }
        #tab-content6 .settings-weather-grid {
            display: grid;
            grid-template-columns: minmax(0, 1.2fr) minmax(260px, 0.8fr);
            gap: 24px;
            align-items: start;
        }
        #tab-content6 .settings-weather-units {
            display: grid;
            gap: 10px;
            padding-left: 20px;
            border-left: 1px solid var(--settings-border);
        }
        #tab-content6 .settings-weather-units .settings-row > label:first-child { flex-basis: 155px; }
        #tab-content6 #TimeZoneSelect, #tab-content6 #CitySelect { width: min(100%, 300px); }
        #tab-content6 #BTname { width: min(100%, 220px); }
        #tab-content6 #CityLong, #tab-content6 #CityLat { width: 110px; }
        #tab-content6 #timeSpeechLang { width: 76px; }
        .about-card {
            background: #1e293b;
            border: 1px solid rgba(56, 189, 248, 0.3);
            border-radius: 10px;
            padding: 18px 20px;
            margin-bottom: 14px;
            line-height: 1.6;
        }
        .about-card h2 { margin: 0 0 8px; color: #38bdf8; font-size: 1.35rem; }
        .about-specs {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(220px, 1fr));
            gap: 8px 18px;
            margin: 12px 0 0;
            padding: 12px 0 0;
            border-top: 1px solid rgba(56, 189, 248, 0.2);
            font-size: 14px;
            color: #cbd5e1;
        }
        .about-specs strong { color: #fbbf24; }
        @media (max-width: 760px) {
            #tab-content6 .settings-grid { grid-template-columns: minmax(0, 1fr); }
        }
        @media (max-width: 420px) {
            #tab-content6 .settings-card { padding: 14px; }
            #tab-content6 .settings-action-list { grid-template-columns: minmax(0, 1fr); }
            #tab-content6 .settings-row > label:first-child,
            #tab-content6 .settings-row .settings-control { flex-basis: 100%; }
        }
        #stationsTable tbody tr:hover {
            background-color: #1d4ed8 !important;
            color: #ffffff !important;
        }
        img[onclick]:active, button:active {
            transform: scale(0.95);
            opacity: 0.85;
        }
        .ws-badge {
            display: inline-block; padding: 2px 9px; border-radius: 12px;
            font-size: 12px; font-weight: 700; vertical-align: middle; margin-left: 8px;
        }
        .ws-ok   { background: rgba(74, 222, 128, 0.16); color: #4ade80; border: 1px solid #4ade80; }
        .ws-warn { background: rgba(251, 191, 36, 0.16); color: #fbbf24; border: 1px solid #fbbf24; }
        .ws-err  { background: rgba(248, 113, 113, 0.16); color: #f87171; border: 1px solid #f87171; }
        .sd-toolbar {
            display: flex; flex-wrap: wrap; align-items: center; gap: 8px;
            margin-bottom: 8px; padding: 8px 10px;
            background: #0f172a; border: 1px solid #334155; border-radius: 8px;
        }
        .sd-toolbar button {
            min-width: auto; height: 32px; padding: 0 12px; margin: 0; font-size: 14px;
        }
        .sd-path-pill {
            margin-left: auto; font-family: Consolas, monospace; font-size: 13px;
            color: #38bdf8; background: #1e293b; padding: 4px 10px;
            border-radius: 6px; border: 1px solid #334155; max-width: 360px;
            overflow: hidden; text-overflow: ellipsis; white-space: nowrap;
        }
        </style>
    </head>

<script>

// global variables and functions
/* eslint-disable no-unused-vars, no-undef */
var I2S_eq_DB = ['-12', '-11', '-10', ' -9', ' -8', ' -7', ' -6', ' -5', ' -4', ' -3', ' -2', ' -1', '  0', ' +1', ' +2', ' +3', ' +4', ' +5', ' +6', ' +7', ' +8', ' +9', '+10', '+11', '+12']

var I2S_eq_Val = [-12, -11, -10, -9, -8, -7, -6, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]

var tft_size = 0        // (0)320x240, (1)480x320, (2)800x480, (3)1024x600
var ir_buttons


// ---- websocket section------------------------

var socket = null;
var host = location.hostname;
var tm = null;
var pingIntervalId = null;
var reconnectTimeout = null;
let currentReconnectDelay = 1000;
const maxReconnectDelay = 10000;
let reconnectAttempts = 0;

var IR_addr = "";
let ir_arr = new Array(23);
var bt_RxTx = 'TX';
var state = 'RADIO';
var cur_volumeSteps = 21;
var stationsLoaded = false;
var tableDataDirty = false;
var audioTreeLoaded = false;
var webTerminalOn = false;
var currentStationFile = "/Stations/AIR.json";
var cityList = [];
var lastSyncStatus = "";
var lastLogoObjUrl = null;

function setWsBadge(cls, txt) {
    const el = document.getElementById("wsStatusBadge");
    if (!el) return;
    el.className = "ws-badge " + cls;
    el.textContent = txt;
}

function wsSend(msg) {
    if (socket && socket.readyState === WebSocket.OPEN) {
        socket.send(msg);
        return true;
    }
    setWsBadge("ws-warn", "Reconnecting...");
    if (!socket || socket.readyState === WebSocket.CLOSED) connect();
    return false;
}

function triggerStationSync() {
    if (!wsSend("sync_stations")) {
        toastr.warning("WebSocket reconnecting - please try again.");
        return;
    }
    updateSyncStatusUI("Sync requested...");
    toastr.info("Radio Browser station sync started...");
}

function updateSyncStatusUI(text) {
    const el1 = document.getElementById("sync_status_tab2");
    const el2 = document.getElementById("sync_status_tab6");
    if (el1) el1.textContent = text;
    if (el2) el2.textContent = text;
}

function updateSyncInfoUI(jsonStr) {
    let d;
    try { d = JSON.parse(jsonStr); } catch (e) { return; }
    const fmt = (n) => (typeof n === "number" && n > 0) ? n.toLocaleString() : "--";
    const srvTxt = (d.serverTotal > 0) ? fmt(d.serverTotal) : "-- (run sync)";
    const synTxt = (d.syncedTotal > 0) ? fmt(d.syncedTotal) : "--";
    const devTxt = `${fmt(d.deviceTotal)} (${d.lists || 0} lists)`;
    const capTxt = (d.cap && d.cap > 0)
        ? `Max ${d.cap.toLocaleString()}/country (India uncapped)`
        : `None - Uncapped (working audio only)`;
    const html =
        `<span><strong style="color:#fbbf24;">Last Sync:</strong> ${d.lastSync || "Never"}</span>` +
        `<span><strong style="color:#38bdf8;">Server:</strong> ${srvTxt}</span>` +
        `<span><strong style="color:#4ade80;">Synced:</strong> ${synTxt} | ` +
        `<strong style="color:#4ade80;">Device:</strong> ${devTxt}</span>` +
        `<span><strong style="color:#f59e0b;">Cap:</strong> ${capTxt}</span>`;
    ["sync_info_tab2", "sync_info_tab6"].forEach(id => {
        const el = document.getElementById(id);
        if (el) el.innerHTML = html;
    });
}

function ping() {
    if (socket && socket.readyState === WebSocket.OPEN) {
        socket.send("ping");
        clearTimeout(tm);
        tm = setTimeout(function () {
            console.warn('Ping/Pong timeout - recycling WebSocket.');
            setWsBadge("ws-warn", "Reconnecting...");
            if (socket) { try { socket.close(); } catch (e) {} }
        }, 15000);
    }
}

function connect() {
    if (reconnectTimeout) {
        clearTimeout(reconnectTimeout);
        reconnectTimeout = null;
    }
    if (socket && (socket.readyState === WebSocket.OPEN || socket.readyState === WebSocket.CONNECTING)) {
        return;
    }

    const label = reconnectAttempts > 0 ? ("Reconnecting (" + reconnectAttempts + ")...") : "Connecting...";
    setWsBadge("ws-warn", label);

    reconnectTimeout = setTimeout(function () {
        socket = new WebSocket('ws://' + window.location.hostname + ':81/');

        socket.onopen = function () {
            setWsBadge("ws-ok", "Connected");
            toastr.clear();
            currentReconnectDelay = 1000;
            reconnectAttempts = 0;

            if (pingIntervalId) clearInterval(pingIntervalId);
            pingIntervalId = setInterval(ping, 20000);

            const initCmds = [
                'get_tftSize',
                'get_mute',
                'get_tone',
                'get_stationGroups',
                'get_stationFile',
                'get_syncStatus',
                'get_timeAnnouncement',
                'get_sleepMode',
                'set_terminal=' + (webTerminalOn ? '1' : '0')
            ];
            initCmds.forEach((c, idx) => {
                setTimeout(() => { wsSend(c); }, idx * 40);
            });
        };

        socket.onclose = function () {
            clearTimeout(tm);
            if (pingIntervalId) { clearInterval(pingIntervalId); pingIntervalId = null; }
            socket = null;
            reconnectAttempts++;
            setWsBadge("ws-err", "Disconnected");
            const waitMs = currentReconnectDelay;
            currentReconnectDelay = Math.min(currentReconnectDelay * 2, maxReconnectDelay);
            reconnectTimeout = setTimeout(connect, waitMs);
        };

        socket.onerror = function () {
            if (socket && socket.readyState !== WebSocket.CLOSED) {
                try { socket.close(); } catch (e) {}
            }
        };

        socket.onmessage = function(event) {
            clearTimeout(tm);
            var socketMsg = event.data;
            var n   = socketMsg.indexOf('=');
            var msg = '';
            var val = '';
            if (n >= 0) {
                msg  = socketMsg.substring(0, n);
                val  = socketMsg.substring(n + 1);
            } else {
                msg = socketMsg;
            }

            switch(msg) {
            case "pong":
                                        clearTimeout(tm);
                                        console.log("pong");
                                        reconnectAttempts = 0;
                                        toastr.clear();
                                        break;
            case "stationGroups":
                                        populateCountryDropdowns(val);
                                        break;
            case "searchResults":
                                        renderWorldSearchResults(val);
                                        break;
            case "stationFile":
                                        if (val && val.startsWith("/")) {
                                            const changed = (val !== currentStationFile) || !stationsLoaded;
                                            currentStationFile = val;
                                            const lbl = document.getElementById("activeStationFileLbl");
                                            if (lbl) lbl.textContent = currentStationFile;
                                            syncCountryDropdowns(currentStationFile);
                                            if (changed) {
                                                loadStationsFromSD(currentStationFile)
                                                    .then((ok) => {
                                                        stationsLoaded = ok;
                                                        if (ok) wsSend('to_listen');
                                                    });
                                            }
                                        }
                                        break;
            case "syncStatus":
                                        updateSyncStatusUI(val);
                                        if (val.startsWith("Synced ") && lastSyncStatus !== "" && val !== lastSyncStatus) {
                                            toastr.success(val);
                                            wsSend("get_stationGroups");
                                        }
                                        lastSyncStatus = val;
                                        break;
            case "syncInfo":
                                        updateSyncInfoUI(val);
                                        break;
            case "mute":                if(val == '1'){ document.getElementById('Mute').src = 'SD/png/Button_Mute_Red.png'
                                                        resultstr1.value = "mute on"
                                                        console.log("mute on")}
                                        if(val == '0'){ document.getElementById('Mute').src = 'SD/png/Button_Mute_Green.png'
                                                        resultstr1.value = "mute off"
                                                        console.log("mute off")}
                                        break
            case "tone":                resultstr1.value = val
                                        break
            case "settone":             lines = val.split('\n')
                                        for (i = 0; i < (lines.length - 1); i++) {
                                          parts = lines[i].split('=')
                                          setSlider(parts[0], parts[1])
                                        }
                                        break
            case "stationNr":           preselectStationList(val)
                                        break
            case "stationURL":          station.value = val
                                        break
            case "stationLogo":         showScaledLogo('label-logo', val)
                                        break
            case "hardcopy":            showLogo('label-infopic', val)
                                        break
            case "streamtitle":         cmd.value = val
                                        break
            case "homepage":            window.open(val, '_blank')
                                        break
            case "icy_description":     resultstr1.value = val
                                        break
            case "AudioFileList":       getAudioFileList(val)
                                        break
            case "tftSize":             if(val == 's')  { tft_size = 's';
                                                            document.getElementById('canvas').width  = 96;
                                                            document.getElementById('canvas').height = 96;
                                                            const img = document.getElementById('label-infopic');
                                                            img.style.width = '320px'; img.style.height = '240px';
                                        }
                                        if(val == 'm')  { tft_size = 'm';
                                                            document.getElementById('canvas').width  = 128;
                                                            document.getElementById('canvas').height = 128;
                                                            const img = document.getElementById('label-infopic');
                                                            img.style.width = '480px'; img.style.height = '320px';
                                        }
                                        if(val == 'l')  { tft_size = 'l';
                                                            document.getElementById('canvas').width  = 144;
                                                            document.getElementById('canvas').height = 144;
                                                            const img = document.getElementById('label-infopic');
                                                            img.style.width = '800px'; img.style.height = '480px';
                                        }
                                        if(val == 'xl') { tft_size = 'xl';
                                                            document.getElementById('canvas').width  = 232;
                                                            document.getElementById('canvas').height = 232;
                                                            const img = document.getElementById('label-infopic');
                                                            img.style.width = '1024px'; img.style.height = '600px';
                                        }
                                        break
            case  "volume":             resultstr1.value = "Volume is now " + val;
                                        break
            case  "volumeSteps":        showVolumeSteps(val)
                                        cur_volumeSteps = val
                                        loadRingVolume()
                                        loadVolumeAfterAlarm()
                                        break
            case  "ringVolume":         showRingvolume(val)
                                        break
            case  "volAfterAlarm":      showVolumeAfterAlarm(val)
                                        break
            case  "SD_playFile":        resultstr3.value = "Audio file is " + val;
                                        break
            case  "SD_playFolder":      resultstr3.value = "Play all: " + val;
                                        break
            case  "stopfile":           resultstr3.value = val;
                                        break
            case  "resumefile":         resultstr3.value = val;
                                        break
            case  "timeAnnouncement":   if(val == '0') document.getElementById('chk_timeSpeech').checked = false;
                                        if(val == '1') document.getElementById('chk_timeSpeech').checked = true;
                                        break
            case "get_timeSpeechLang":  select = document.getElementById('timeSpeechLang')
                                        for (let i = 0; i < select.options.length; i++) {
                                            if (select.options[i].text === val) {
                                                select.selectedIndex = i;
                                                break;
                                            }
                                        }
                                        break
            case "DLNA_Names":          addDLNAServer(val)
                                        break
            case "dlnaContent":         show_DLNA_Content(val)
                                        break
            case "networks":            break
            case "test":                resultstr1.value = val
                                        break
            case "IR_address":          if(state === 'IR' && IR_addr != val){
                                            IR_addr = val
                                            ir_command_A.value = val
                                            wsSend("set_IRaddr=" + val)
                                        }
                                        break
            case "IR_command":          ir_command_C.value = val
                                        break
            case "sleepMode":           var radiobtn = document.getElementById("sleepMode" + val);
                                        if (radiobtn) radiobtn.checked = true;
                                        break;
            case "screensaver":         var ssSel = document.getElementById("selScreensaver");
                                        if (ssSel) ssSel.value = val;
                                        break;
            case "saverOpacity":        var rngOp = document.getElementById("rng_saverOpacity");
                                        var lblOp = document.getElementById("lbl_saverOpacity");
                                        if (rngOp) rngOp.value = val;
                                        if (lblOp) lblOp.textContent = val + "%";
                                        break;
            case "changeState":         if (val == 'RADIO' && state != 'RADIO') showTab1();
                                        if (val == 'PLAYER'&& state != 'PLAYER') showTab3();
                                        if (val == 'DLNA'&& state != 'DLNA') showTab4();
                                        if (val == 'BLUETOOTH'&& state != 'BT') showTab9();
                                        if (val == 'IR_SETTINGS' && state != 'IR') showTab8();
                                        break;
            case "KCX_BT_connected":    if(val == '-1') {showLogo('label-bt-logo', '/png/BT_off.png');}
                                        if(val == '0')  {showLogo('label-bt-logo', '/png/BT.png');}
                                        if(val == '1' && bt_RxTx == 'TX') {showLogo('label-bt-logo', '/png/BT_TX.png');}
                                        if(val == '1' && bt_RxTx == 'RX') {showLogo('label-bt-logo', '/png/BT_RX.png');}
                                        break;
            case "KCX_BT_power":        if(val == '1'){ document.getElementById('BT_Power').src = 'SD/png/BT_Blue.png' }
                                        if(val == '0'){ document.getElementById('BT_Power').src = 'SD/png/BT_Red.png' }
                                        break;
            case "KCX_BT_MEM":          show_BT_memItems(val)
                                        break
            case "KCX_BT_SCANNED":      show_BT_scannedItems(val)
                                        break
            case "KCX_BT_MODE":         if(val ==="TX"){ document.getElementById('label-bt-mode').innerHTML= "EMITTER"; bt_RxTx = 'TX'; }
                                        if(val ==="RX"){ document.getElementById('label-bt-mode').innerHTML= "RECEIVER"; bt_RxTx = 'RX'; }
                                        break;
            case "BT_power":            if(val == '0') document.getElementById('chk_bt').checked = false;
                                        if(val == '1') document.getElementById('chk_bt').checked = true;
                                        break;
            case "BTname":              document.getElementById('BTname').value = val;
                                        break
            case "timezones":           fillTimeZoneSelect(val)
                                        break;
            case "location":            fillCitySelect(val);
                                        break;
            case "temperature_unit":    if(val === "C" || val === "F") document.getElementById("selTempUnit").value = val;
                                        break;
            case "pressure_unit":       if(val === "hPa" || val === "mmHg") document.getElementById("selPressUnit").value = val;
                                        break;
            case "wind_speed_unit":     if(val === "km/h" || val === "m/s" || val === "bft") document.getElementById("selWindUnit").value = val;
                                        break;
            case "serTerminal":         appendToTerminal(val);
                                        break;
            default:                    console.log('unknown message', msg, val)
            }
        }
    }, 100);
}
// ---- end websocket section------------------------


document.addEventListener('readystatechange', event => {
    if (event.target.readyState === 'interactive') { // same as:  document.addEventListener('DOMContentLoaded'...
        // same as  jQuery.ready
        console.log('All HTML DOM elements are accessible')
        document.getElementById('dialog').style.display = 'none' // hide the div (its only a template)
    }
    if (event.target.readyState === 'complete') {
        connect();
    }
})

toastr.options = {
    "closeButton": false,
    "debug": false,
    "newestOnTop": false,
    "progressBar": false,
    "positionClass": "toast-top-right",
    "preventDuplicates": true,
    "preventOpenDuplicates": true,
    "onclick": null,
    "showDuration": "300",
    "hideDuration": "1000",
    "timeOut": "3500",
    "extendedTimeOut": "1000",
    "showEasing": "swing",
    "hideEasing": "linear",
    "showMethod": "fadeIn",
    "hideMethod": "fadeOut"
}

function showTab1 () {
    state = 'RADIO'
    console.log('tab-content1 (Radio)')
    document.getElementById('tab-content1').style.display = 'block'
    document.getElementById('tab-content2').style.display = 'none'
    document.getElementById('tab-content3').style.display = 'none'
    document.getElementById('tab-content4').style.display = 'none'
    document.getElementById('tab-content5').style.display = 'none'
    document.getElementById('tab-content6').style.display = 'none'
    document.getElementById('tab-content7').style.display = 'none'
    document.getElementById('tab-content8').style.display = 'none'
    document.getElementById('tab-content9').style.display = 'none'
    document.getElementById('btn1').src = 'SD/png/Radio_Yellow.png'
    document.getElementById('btn2').src = 'SD/png/Station_Green.png'
    document.getElementById('btn3').src = 'SD/png/MP3_Green.png'
    document.getElementById('btn4').src = 'SD/png/Button_DLNA_Green.png'
    document.getElementById('btn5').src = 'SD/png/Search_Green.png'
    document.getElementById('btn6').src = 'SD/png/Settings_Green.png'
    document.getElementById('btn7').src = 'SD/png/About_Green.png'
    wsSend("change_state=" + "RADIO")
    wsSend("get_mute")
}

function showTab2 () {
    state = 'STATIONS'
    console.log('tab-content2 (Stations)')
    document.getElementById('tab-content1').style.display = 'none'
    document.getElementById('tab-content2').style.display = 'block'
    document.getElementById('tab-content3').style.display = 'none'
    document.getElementById('tab-content4').style.display = 'none'
    document.getElementById('tab-content5').style.display = 'none'
    document.getElementById('tab-content6').style.display = 'none'
    document.getElementById('tab-content7').style.display = 'none'
    document.getElementById('tab-content8').style.display = 'none'
    document.getElementById('tab-content9').style.display = 'none'
    document.getElementById('btn1').src = 'SD/png/Radio_Green.png'
    document.getElementById('btn2').src = 'SD/png/Station_Yellow.png'
    document.getElementById('btn3').src = 'SD/png/MP3_Green.png'
    document.getElementById('btn4').src = 'SD/png/Button_DLNA_Green.png'
    document.getElementById('btn5').src = 'SD/png/Search_Green.png'
    document.getElementById('btn6').src = 'SD/png/Settings_Green.png'
    document.getElementById('btn7').src = 'SD/png/About_Green.png'
    if (tableDataDirty) loadTableData();
    wsSend("get_syncStatus");
}

function showTab3 () {
    state = 'PLAYER'
    console.log('tab-content3 (Audio Player)')
    document.getElementById('tab-content1').style.display = 'none'
    document.getElementById('tab-content2').style.display = 'none'
    document.getElementById('tab-content3').style.display = 'block'
    document.getElementById('tab-content4').style.display = 'none'
    document.getElementById('tab-content5').style.display = 'none'
    document.getElementById('tab-content6').style.display = 'none'
    document.getElementById('tab-content7').style.display = 'none'
    document.getElementById('tab-content8').style.display = 'none'
    document.getElementById('tab-content9').style.display = 'none'
    document.getElementById('btn1').src = 'SD/png/Radio_Green.png'
    document.getElementById('btn2').src = 'SD/png/Station_Green.png'
    document.getElementById('btn3').src = 'SD/png/MP3_Yellow.png'
    document.getElementById('btn4').src = 'SD/png/Button_DLNA_Green.png'
    document.getElementById('btn5').src = 'SD/png/Search_Green.png'
    document.getElementById('btn6').src = 'SD/png/Settings_Green.png'
    document.getElementById('btn7').src = 'SD/png/About_Green.png'
    if (!audioTreeLoaded) {
        audioTreeLoaded = true;
        audioPlayer_buildFileSystemTree("/");
    }
    wsSend("change_state=" + "PLAYER")
}

function showTab4 () {
    state = 'DLNA'
    console.log('tab-content4 (DLNA)')
    document.getElementById('tab-content1').style.display = 'none'
    document.getElementById('tab-content2').style.display = 'none'
    document.getElementById('tab-content3').style.display = 'none'
    document.getElementById('tab-content4').style.display = 'block'
    document.getElementById('tab-content5').style.display = 'none'
    document.getElementById('tab-content6').style.display = 'none'
    document.getElementById('tab-content7').style.display = 'none'
    document.getElementById('tab-content8').style.display = 'none'
    document.getElementById('tab-content9').style.display = 'none'
    document.getElementById('btn1').src = 'SD/png/Radio_Green.png'
    document.getElementById('btn2').src = 'SD/png/Station_Green.png'
    document.getElementById('btn3').src = 'SD/png/MP3_Green.png'
    document.getElementById('btn4').src = 'SD/png/Button_DLNA_Yellow.png'
    document.getElementById('btn5').src = 'SD/png/Search_Green.png'
    document.getElementById('btn6').src = 'SD/png/Settings_Green.png'
    document.getElementById('btn7').src = 'SD/png/About_Green.png'
    clearDLNAServerList(0)
    wsSend('DLNA_getServer')
    wsSend("change_state=" + "DLNA")
}

function showTab5 () {
    state = 'SEARCH'
    console.log('tab-content5 (Search Stations)')
    document.getElementById('tab-content1').style.display = 'none'
    document.getElementById('tab-content2').style.display = 'none'
    document.getElementById('tab-content3').style.display = 'none'
    document.getElementById('tab-content4').style.display = 'none'
    document.getElementById('tab-content5').style.display = 'block'
    document.getElementById('tab-content6').style.display = 'none'
    document.getElementById('tab-content7').style.display = 'none'
    document.getElementById('tab-content8').style.display = 'none'
    document.getElementById('tab-content9').style.display = 'none'
    document.getElementById('btn1').src = 'SD/png/Radio_Green.png'
    document.getElementById('btn2').src = 'SD/png/Station_Green.png'
    document.getElementById('btn3').src = 'SD/png/MP3_Green.png'
    document.getElementById('btn4').src = 'SD/png/Button_DLNA_Green.png'
    document.getElementById('btn5').src = 'SD/png/Search_Yellow.png'
    document.getElementById('btn6').src = 'SD/png/Settings_Green.png'
    document.getElementById('btn7').src = 'SD/png/About_Green.png'
    document.getElementById("RB_search").value = "";
}

function showTab6 () {
    state = 'SETTINGS'
    console.log('tab-content5 (Search Stations)')
    document.getElementById('tab-content1').style.display = 'none'
    document.getElementById('tab-content2').style.display = 'none'
    document.getElementById('tab-content3').style.display = 'none'
    document.getElementById('tab-content4').style.display = 'none'
    document.getElementById('tab-content5').style.display = 'none'
    document.getElementById('tab-content6').style.display = 'block'
    document.getElementById('tab-content7').style.display = 'none'
    document.getElementById('tab-content8').style.display = 'none'
    document.getElementById('tab-content9').style.display = 'none'
    document.getElementById('btn1').src = 'SD/png/Radio_Green.png'
    document.getElementById('btn2').src = 'SD/png/Station_Green.png'
    document.getElementById('btn3').src = 'SD/png/MP3_Green.png'
    document.getElementById('btn4').src = 'SD/png/Button_DLNA_Green.png'
    document.getElementById('btn5').src = 'SD/png/Search_Green.png'
    document.getElementById('btn6').src = 'SD/png/Settings_Yellow.png'
    document.getElementById('btn7').src = 'SD/png/About_Green.png'
    loadRingVolume()
    loadVolumeAfterAlarm()
    loadVolumeSteps()
    wsSend('get_ringVolume')
    wsSend('get_volAfterAlarm')
    wsSend("get_timeAnnouncement")
    wsSend("get_timeSpeechLang")
    wsSend("get_timeZones")  // fetch timezones_json
    wsSend("get_locations")  // fetch locations_json
    wsSend("get_temperature_unit")
    wsSend("get_pressure_unit")
    wsSend("get_wind_speed_unit")
    wsSend("get_bt_power")
    wsSend("get_BTname")
    wsSend("get_sleepMode")
    wsSend("get_screensaver")
    wsSend("get_saverOpacity")
    wsSend("get_syncStatus")
}

function showTab7 () {
    state = 'ABOUT'
    console.log('tab-content6 (About)')
    document.getElementById('tab-content1').style.display = 'none'
    document.getElementById('tab-content2').style.display = 'none'
    document.getElementById('tab-content3').style.display = 'none'
    document.getElementById('tab-content4').style.display = 'none'
    document.getElementById('tab-content5').style.display = 'none'
    document.getElementById('tab-content6').style.display = 'none'
    document.getElementById('tab-content7').style.display = 'block'
    document.getElementById('tab-content8').style.display = 'none'
    document.getElementById('tab-content9').style.display = 'none'
    document.getElementById('btn1').src = 'SD/png/Radio_Green.png'
    document.getElementById('btn2').src = 'SD/png/Station_Green.png'
    document.getElementById('btn3').src = 'SD/png/MP3_Green.png'
    document.getElementById('btn4').src = 'SD/png/Button_DLNA_Green.png'
    document.getElementById('btn5').src = 'SD/png/Search_Green.png'
    document.getElementById('btn6').src = 'SD/png/Settings_Green.png'
    document.getElementById('btn7').src = 'SD/png/About_Yellow.png'
}

function showTab8 () {  // Remote Control
    state = 'IR'
    console.log('tab-content7 (Remote Control)')
    document.getElementById('tab-content1').style.display = 'none'
    document.getElementById('tab-content2').style.display = 'none'
    document.getElementById('tab-content3').style.display = 'none'
    document.getElementById('tab-content4').style.display = 'none'
    document.getElementById('tab-content5').style.display = 'none'
    document.getElementById('tab-content6').style.display = 'none'
    document.getElementById('tab-content7').style.display = 'none'
    document.getElementById('tab-content8').style.display = 'block'
    document.getElementById('tab-content9').style.display = 'none'
    document.getElementById('btn1').src = 'SD/png/Radio_Green.png'
    document.getElementById('btn2').src = 'SD/png/Station_Green.png'
    document.getElementById('btn3').src = 'SD/png/MP3_Green.png'
    document.getElementById('btn4').src = 'SD/png/Button_DLNA_Green.png'
    document.getElementById('btn5').src = 'SD/png/Search_Green.png'
    document.getElementById('btn6').src = 'SD/png/Settings_Green.png'
    document.getElementById('btn7').src = 'SD/png/About_Green.png'
    loadFileFromSD("/ir_buttons.json", "application/json")
        .then(data => { ir_buttons = data; writeJSONToTable(ir_buttons); });
    wsSend("change_state=" + "IR_SETTINGS")
}

function showTab9 () {  // KCX BT Emitter
    state = 'BT'
    console.log('tab-content8 (Remote Control)')
    document.getElementById('tab-content1').style.display = 'none'
    document.getElementById('tab-content2').style.display = 'none'
    document.getElementById('tab-content3').style.display = 'none'
    document.getElementById('tab-content4').style.display = 'none'
    document.getElementById('tab-content5').style.display = 'none'
    document.getElementById('tab-content6').style.display = 'none'
    document.getElementById('tab-content7').style.display = 'none'
    document.getElementById('tab-content8').style.display = 'none'
    document.getElementById('tab-content9').style.display = 'block'
    document.getElementById('btn1').src = 'SD/png/Radio_Green.png'
    document.getElementById('btn2').src = 'SD/png/Station_Green.png'
    document.getElementById('btn3').src = 'SD/png/MP3_Green.png'
    document.getElementById('btn4').src = 'SD/png/Button_DLNA_Green.png'
    document.getElementById('btn5').src = 'SD/png/Search_Green.png'
    document.getElementById('btn6').src = 'SD/png/Settings_Green.png'
    document.getElementById('btn7').src = 'SD/png/About_Green.png'
    wsSend("change_state=" + "BLUETOOTH")
    wsSend('KCX_BT_connected')  // is connected?
    wsSend('KCX_BT_scanned')    // get scanned items
    wsSend('KCX_BT_mem')        // get saved items
    wsSend('KCX_BT_getPower')   // get power state
    wsSend('KCX_BT_getMode')    // get mode (TX or RX)
}


function saveTextFileToSD (fileName, content) {
    var fd = new FormData()
    fd.append('Text=', content)
    var theUrl = 'upload_text_file?' + fileName + '&version=' + Math.random()
    var xhr = new XMLHttpRequest()
    xhr.timeout = 2000; // time in milliseconds
    xhr.open('POST', theUrl, true)
    xhr.ontimeout = (e) => {
        // XMLHttpRequest timed out.
        alert(filename + ' not uploaded, timeout')
    }
    xhr.onreadystatechange = function () { // Call a function when the state changes.
        if (xhr.readyState === 4) {
            if (xhr.status === 200) alert(fileName + ' successfully uploaded')
            else alert(fileName + ' not successfully uploaded')
        }
    }
    xhr.send(fd) // send
}

async function saveJsonFileToSD(filename, content) {
    try {
        const cacheBuster = new Date().getTime();
        const response = await fetch("SD_Upload?" + encodeURIComponent(filename) + "&cb=" + cacheBuster, {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
                'X-Filename': filename
            },
            body: (content),
        });
        if (!response.ok) {
            throw new Error('Error saving the file: ' + response.statusText);
        }
        const result = await response.text();
        console.log('File saved successfully:', result);
    } catch (error) {
        console.error('There was a problem: ', error);
    }
}

async function loadFileFromSD(file_name, content_type) {
    try {
        const cacheBuster = new Date().getTime();
        const response = await fetch("SD_Download?" + encodeURIComponent(file_name) + "&cb=" + cacheBuster, {
            method: 'GET',
            headers: {
                'Content-Type': content_type
            }
        });
        if (!response.ok) {
            throw new Error(`Error loading the file: ${response.statusText}`);
        }
        const content = await response.text();
    if (content) {
            console.log('File loaded successfully:', content);
            return content;
        } else {
            return [""];
        }
    } catch (error) {
        console.error('Error loading file from SD:', error);
        return [""];
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------
// --------------------------------------------------------- TAB RADIO -------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------------------------------------
async function showLogo(id, src, timeoutMs = 15000) {
    const img = document.getElementById(id);
    const url = "/SD" + src + "?" + Date.now();

    const controller = new AbortController();
    const timer = setTimeout(() => controller.abort(), timeoutMs);

    try {
        const response = await fetch(url, { signal: controller.signal });
        if (!response.ok) throw new Error(response.statusText);

        const blob = await response.blob();
        if (id === "label-logo" && lastLogoObjUrl) { URL.revokeObjectURL(lastLogoObjUrl); }
        const objUrl = URL.createObjectURL(blob);
        if (id === "label-logo") lastLogoObjUrl = objUrl;
        img.src = objUrl;
    } catch (e) {
        console.warn("Logo load failed:", e);
        img.src = ""; // fallback
    } finally {
        clearTimeout(timer);
    }
}

async function showScaledLogo(id, src, size = 200, timeoutMs = 15000) {
    const img = document.getElementById(id);

    img.style.width = size + "px";
    img.style.height = size + "px";
    img.style.objectFit = "contain";

    await showLogo(id, src, timeoutMs);
}


function test(){
    wsSend("test=")
}

function populateCountryDropdowns(jsonStr) {
    let groups = [];
    try { groups = JSON.parse(jsonStr); } catch (e) { console.error("stationGroups parse error:", e); return; }
    ["countrySelect", "countrySelectTab2"].forEach(id => {
        const sel = document.getElementById(id);
        if (!sel) return;
        sel.innerHTML = "";
        groups.forEach(g => {
            const opt = document.createElement("option");
            opt.value = g[1];
            opt.textContent = `${g[0]} (${g[2]})`;
            sel.appendChild(opt);
        });
    });
    syncCountryDropdowns(currentStationFile);
}

function syncCountryDropdowns(filePath) {
    ["countrySelect", "countrySelectTab2"].forEach(id => {
        const sel = document.getElementById(id);
        if (sel && filePath) sel.value = filePath;
    });
}

function handleCountrySelect(selCtrl) {
    const filePath = selCtrl.value;
    if (!filePath || !filePath.startsWith("/")) return;
    currentStationFile = filePath;
    syncCountryDropdowns(filePath);
    const lbl = document.getElementById("activeStationFileLbl");
    if (lbl) lbl.textContent = currentStationFile;
    loadStationsFromSD(currentStationFile).then((ok) => {
        stationsLoaded = ok;
        const preset = document.getElementById("preset");
        if (preset && preset.options.length > 0) {
            const hint = document.createElement("option");
            hint.value = "-1";
            hint.textContent = `-- Select a station (${preset.options.length} available) --`;
            hint.selected = true;
            preset.insertBefore(hint, preset.firstChild);
        }
    });
}

function handleStation (presctrl) { // tab Radio: preset, select a station
    if (!presctrl.value || presctrl.value === "-1") return;
    cmd.value = ''
    console.log("Playing:", currentStationFile, presctrl.value)
    wsSend('set_group_station=' + currentStationFile + '&' + presctrl.value)
}

function runWebWorldSearch() {
    const inp = document.getElementById("worldSearchInput");
    const box = document.getElementById("worldSearchResults");
    if (!inp || !box) return;
    const q = inp.value.trim();
    if (!q) {
        box.style.display = "none";
        box.innerHTML = "";
        return;
    }
    if (!socket || socket.readyState !== WebSocket.OPEN) {
        toastr.warning("WebSocket not connected.");
        return;
    }
    box.style.display = "block";
    box.innerHTML = '<div style="padding:8px 10px; color:#38bdf8;">Searching all countries...</div>';
    wsSend("search_stations=" + q);
}

function clearWebWorldSearch() {
    const inp = document.getElementById("worldSearchInput");
    const box = document.getElementById("worldSearchResults");
    if (inp) inp.value = "";
    if (box) { box.style.display = "none"; box.innerHTML = ""; }
}

function renderWorldSearchResults(jsonStr) {
    const box = document.getElementById("worldSearchResults");
    if (!box) return;
    let hits = [];
    try { hits = JSON.parse(jsonStr); } catch (e) { console.error("searchResults parse error:", e); return; }
    box.style.display = "block";
    if (!hits.length) {
        box.innerHTML = '<div style="padding:8px 10px; color:#facc15;">No matching stations found across all countries.</div>';
        return;
    }
    box.innerHTML = "";
    const hdr = document.createElement("div");
    hdr.style.cssText = "padding:6px 10px; font-size:13px; color:#94a3b8; border-bottom:1px solid #334155;";
    hdr.textContent = `Found ${hits.length} station(s) — click to play:`;
    box.appendChild(hdr);

    hits.forEach(h => {
        const row = document.createElement("div");
        row.style.cssText = "padding:7px 10px; cursor:pointer; border-bottom:1px solid #1e293b; display:flex; justify-content:space-between; gap:10px;";
        row.onmouseenter = () => { row.style.background = "#1d4ed8"; };
        row.onmouseleave = () => { row.style.background = "transparent"; };
        row.onclick = () => { playWorldSearchHit(h[1], h[2]); };

        const left = document.createElement("span");
        left.style.color = "#f8fafc";
        left.textContent = (h[4] ? `[${h[4]}] ` : "") + h[3];

        const right = document.createElement("span");
        right.style.cssText = "color:#fbbf24; font-size:13px; white-space:nowrap;";
        right.textContent = h[0];

        row.appendChild(left);
        row.appendChild(right);
        box.appendChild(row);
    });
}

function playWorldSearchHit(filePath, staNr) {
    cmd.value = "";
    currentStationFile = filePath;
    syncCountryDropdowns(filePath);
    const lbl = document.getElementById("activeStationFileLbl");
    if (lbl) lbl.textContent = currentStationFile;
    loadStationsFromSD(currentStationFile).then((ok) => {
        stationsLoaded = ok;
        preselectStationList(staNr);
    });
    wsSend("set_group_station=" + filePath + "&" + staNr);
}

function setstation () { // Radio: button play - Enter a streamURL here....
    var sel = document.getElementById('preset')
    sel.selectedIndex = 0
    cmd.value = ''
    var theUrl =  station.value;
    theUrl = theUrl.replace(/%3d/g, '=') // %3d convert to =
    theUrl = theUrl.replace(/%21/g, '!') //
    theUrl = theUrl.replace(/%22/g, '"') //
    theUrl = theUrl.replace(/%23/g, '#') //
    theUrl = theUrl.replace(/%3f/g, '?') //
    theUrl = theUrl.replace(/%40/g, '@') //
    wsSend("stationURL=" + theUrl)
}

function setSlider (elmnt, value) {
    console.log("setSlider", elmnt, value)
    if (elmnt === 'LowPass' ) { v = parseInt(value, 10) + 12; slider_LP_set(v); }
    if (elmnt === 'BandPass') { v = parseInt(value, 10) + 12; slider_BP_set(v); }
    if (elmnt === 'HighPass') { v = parseInt(value, 10) + 12; slider_HP_set(v); }
    if (elmnt === 'Balance')  slider_BAL_set(value)
}

function slider_LP_mouseUp () { // Slider LowPass mouseupevent
    handlectrl('LowPass', I2S_eq_Val[LowPass.value])
    console.log('LowPass=%i', Number(LowPass.value));
}

function slider_LP_change () { //  Slider LowPass changeevent
    console.log('LowPass=%i', Number(LowPass.value))
    document.getElementById('label_LP_value').innerHTML = I2S_eq_DB[LowPass.value]
}

function slider_LP_set (value) { // set Slider LowPass
    var val = Number(value)
    document.getElementById('LowPass').value = val
    document.getElementById('label_LP_value').innerHTML = I2S_eq_DB[LowPass.value]
    console.log('LowPass=%i', val)
}

function slider_BP_mouseUp () { // BandPass mouseupevent
    handlectrl('BandPass', I2S_eq_Val[BandPass.value])
    console.log('BandPass=%i', Number(BandPass.value));
}

function slider_BP_change () { //  BandPass changeevent
    console.log('BandPass=%i', Number(BandPass.value))
    document.getElementById('label_BP_value').innerHTML = I2S_eq_DB[BandPass.value]
}

function slider_BP_set (value) { // set Slider BandPass
    var val = Number(value)
    document.getElementById('BandPass').value = val
    document.getElementById('label_BP_value').innerHTML = I2S_eq_DB[BandPass.value]
    console.log('BandPass=%i', val)
}

function slider_HP_mouseUp () { // Slider HighPass mouseupevent
    handlectrl('HighPass', I2S_eq_Val[HighPass.value])
    console.log('HighPass=%i', Number(HighPass.value));
}

function slider_HP_change () { //  Slider HighPass changeevent
    console.log('HighPass=%i', Number(HighPass.value))
    document.getElementById('label_HP_value').innerHTML = I2S_eq_DB[HighPass.value]
}

function slider_HP_set (value) { // set Slider HighPass
    var val = Number(value)
    document.getElementById('HighPass').value = val
    document.getElementById('label_HP_value').innerHTML = I2S_eq_DB[HighPass.value]
    console.log('HighPass=%i', val)
}

function slider_BAL_mouseUp () { // Slider Balance mouseupevent
    handlectrl('Balance', Balance.value)
    console.log('Balance=%i', Number(Balance.value));
}

function slider_BAL_change () { //  Slider Balance changeevent
    var bal = Number(Balance.value)
    bal_str = " 0 / 0 "
    if(Number(Balance.value) < 0) bal_str = Balance.value + " / 0"
    if(Number(Balance.value) > 0) bal_str = "0 / -" + Balance.value
    console.log('Balance=%i', Number(Balance.value))
    document.getElementById('label_BAL_value').innerHTML = bal_str
}

function slider_BAL_set (value) { // set Slider Balance
    var val = Number(value)
    bal_str = " 0 / 0 "
    if(val < 0) bal_str = val + " / 0"
    if(val > 0) bal_str = "0 / -" + val
    document.getElementById('Balance').value = val
    document.getElementById('label_BAL_value').innerHTML = bal_str
    console.log('Balance=%i', val)
}

function handlectrl (id, val) { // Radio: BP,BP,TP, BAL
    var theUrl = id + "=" + val
    console.log(theUrl)
    wsSend(theUrl)
}
//----------------------------------------------------------------------------------------------------------------------------------------------------
// -------------------------------------------------------------- TAB CONFIG -------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------------------------------------
let tableData = [];

var selectedRowIndex = null;
var stationsTableDelegated = false;

function initStationsTableEvents() {
    if (stationsTableDelegated) return;
    const tbody = document.getElementById('stationsTable').querySelector('tbody');
    if (!tbody) return;
    stationsTableDelegated = true;
    tbody.addEventListener('click', function (e) {
        const cell = e.target.closest('td');
        if (!cell) return;
        const rIdx = parseInt(cell.parentElement.dataset.rowIndex, 10);
        if (!isNaN(rIdx)) editCell(cell, rIdx, cell.cellIndex);
    });
    tbody.addEventListener('contextmenu', function (e) {
        const row = e.target.closest('tr');
        if (!row) return;
        e.preventDefault();
        selectedRowIndex = parseInt(row.dataset.rowIndex, 10);
        showContextMenu(e);
    });
    tbody.addEventListener('mouseover', function (e) {
        const row = e.target.closest('tr');
        if (!row) return;
        const info = document.getElementById('stationInfo');
        const rIdx = parseInt(row.dataset.rowIndex, 10);
        if (info && !isNaN(rIdx)) {
            info.textContent = `Station: ${rIdx + 1} / ${tableData.length}`;
        }
    });
}

function loadTableData() {
    initStationsTableEvents();
    const tbody = document.getElementById('stationsTable').querySelector('tbody');
    const frag = document.createDocumentFragment();
    const base = 'padding:6px;border:1px solid #334155;white-space:nowrap;' +
                 'cursor:pointer;height:26px;overflow:hidden;text-overflow:ellipsis;';
    const styles = [
        base + 'text-align:center;min-width:40px;width:42px;max-width:44px;',
        base + 'text-align:center;min-width:45px;width:47px;max-width:50px;',
        base + 'text-align:left;width:140px;max-width:220px;',
        base + 'text-align:left;width:220px;max-width:340px;'
    ];
    for (let r = 0; r < tableData.length; r++) {
        const tr = document.createElement('tr');
        tr.className = 'table-row';
        tr.dataset.rowIndex = String(r);
        tr.style.backgroundColor = (r % 2 === 1) ? '#1e293b' : '#0f172a';
        const rowData = tableData[r];
        for (let c = 0; c < rowData.length; c++) {
            const td = document.createElement('td');
            td.style.cssText = styles[c] || styles[3];
            td.textContent = rowData[c];
            tr.appendChild(td);
        }
        frag.appendChild(tr);
    }
    tbody.innerHTML = '';
    tbody.appendChild(frag);
    tableDataDirty = false;
}
function editCell(cell, rowIndex, cellIndex) {
    if (cell.querySelector('input')) return; // Prevent duplicate input fields
    const originalContent = cell.textContent.trim();
    const cellWidth = cell.clientWidth - 5;
    cell.style.width = `${cellWidth}px`;
    const inputFieldWidth = cellWidth - 15;
    const input = document.createElement('input');
    input.type = 'text';
    input.value = originalContent;
    input.dataset.originalValue = originalContent;
    input.style.cssText = `width:${inputFieldWidth}px;background:#020617;color:#f8fafc;border:1px solid #38bdf8;font-size:${window.getComputedStyle(cell).fontSize};font-family:${window.getComputedStyle(cell).fontFamily};`;
    cell.textContent = '';
    cell.appendChild(input);
    input.focus();
    input.addEventListener('blur', function () {
        let hasChanged = true;
        let newValue = input.value.trim();
        const originalValue = input.dataset.originalValue;
        if (newValue !== originalValue) {
            const validValues = ['*', '1', '2', '3'];
            if (cellIndex == 0 && !validValues.includes(newValue)) {
                newValue = '';
                hasChanged = false;
            }
            cell.textContent = newValue;
            tableData[rowIndex][cellIndex] = newValue;
            saveJsonFileToSD(currentStationFile, JSON.stringify(tableData, 0, 2));
            if (hasChanged) showMessage1('Station entry updated.');
            updateStationlist();
        } else {
            cell.textContent = originalContent;
        }
    });
    input.addEventListener('keydown', function (event) {
        if (event.key === 'Enter') input.blur();
    });
}

let deletedRowData = ['*', '', '', 'http'];

function insertRow(z) { // z: 0 = above, 1 = below
    const newRowData = deletedRowData;
    if (selectedRowIndex !== null) {
        tableData.splice(selectedRowIndex + z, 0, newRowData);
        loadTableData();
        saveJsonFileToSD(currentStationFile, JSON.stringify(tableData, 0, 2));
        showMessage1('Row successfully inserted.');
        updateStationlist();
    }
    hideContextMenu();
}

function insertLastRow(CountryCode, Name, Url) {
    const newRowData = ['*', CountryCode, Name, Url];
    let rowCount = tableData.length;
    if (rowCount !== null) {
        tableData.splice(rowCount + 1, 0, newRowData);
        loadTableData();
        saveJsonFileToSD(currentStationFile, JSON.stringify(tableData, 0, 2));
        showMessage1('Station added to ' + currentStationFile);
        updateStationlist();
        deletedRowData = ['*', '', '', 'http'];
    }
    hideContextMenu();
}

function deleteRow() {
    if (selectedRowIndex !== null && tableData.length > 1) {
        deletedRowData = tableData[selectedRowIndex];
        tableData.splice(selectedRowIndex, 1);
        loadTableData();
        saveJsonFileToSD(currentStationFile, JSON.stringify(tableData, 0, 2));
        showMessage1('Row was successfully deleted.');
        updateStationlist();
    }
    hideContextMenu();
}

function showContextMenu(event) {
    const contextMenu = document.getElementById('contextMenu');
    contextMenu.style.left = `${event.pageX}px`;
    contextMenu.style.top = `${event.pageY}px`;
    contextMenu.style.display = 'block';
}

function hideContextMenu() {
    document.getElementById('contextMenu').style.display = 'none';
}

function showMessage1(message) {
    console.log(message);
    var notification1 = document.getElementById('notification1');
    notification1.textContent = message;
    notification1.style.display = 'block';
    setTimeout(function() {
        notification1.style.display = 'none';
    }, 3000);
}

window.addEventListener('click', function () {
    hideContextMenu();
});

async function loadStationsFromSD(file_name) {
    try {
        const cacheBuster = new Date().getTime();
        const response = await fetch("SD_Download?" + encodeURIComponent(file_name) + "&cb=" + cacheBuster, {
            method: 'GET',
            headers: { 'Content-Type': 'application/json' }
        });
        if (!response.ok) {
            throw new Error(`Error loading file: ${response.statusText}`);
        }
        const jsonContent = await response.text();
        if (jsonContent) {
            tableData = JSON.parse(jsonContent);
        } else {
            return false;
        }
        tableDataDirty = true;
        if (state === "STATIONS") loadTableData();
        updateStationlist();
    } catch (error) {
        console.error('Error loading station list:', error);
        return false;
    }
    return true;
}

function addRowListeners() {
    const rows = document.getElementsByClassName('table-row');
    const info = document.getElementById('stationInfo');
    for (let i = 0; i < rows.length; i++) {
        rows[i].addEventListener('mouseover', function() {
            for (let j = 0; j < rows.length; j++) {
                rows[j].classList.remove('highlight');
            }
            this.classList.add('highlight');
            info.textContent = `Station: ${i + 1} / ${rows.length}`;
        });
    }
}

function preselectStationList(staNr) {
    const sel = document.getElementById('preset');
    if (!sel) return;
    const target = String(staNr);
    for (let i = 0; i < sel.options.length; i++) {
        if (sel.options[i].value === target) {
            sel.selectedIndex = i;
            return;
        }
    }
}

function updateStationlist() {
    const selectElement = document.getElementById('preset');
    selectElement.innerHTML = '';
    tableData.forEach((row, index) => {
        const option = document.createElement('option');
        const prefixNumber = String(index + 1).padStart(3, '0');
        option.textContent = `${prefixNumber} ${row[2]}`;
        option.value = String(index + 1);
        option.style.color = !['*', '1', '2', '3'].includes(row[0]) ? '#94a3b8' : '#f8fafc';
        selectElement.appendChild(option);
    });
}

function saveStations_json() {
    const blob = new Blob([JSON.stringify(tableData, 0, 2)], { type: 'application/json' });
    const link = document.createElement('a');
    link.href = window.URL.createObjectURL(blob);
    link.download = currentStationFile.split('/').pop() || 'AIR.json';
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
}

function loadStations_json(event) {
    var file = event[0];
    var reader = new FileReader();
    reader.onload = function (event) {
        var data = event.target.result;
        tableData = JSON.parse(data);
        tableDataDirty = true;
        if (state === "STATIONS") loadTableData();
        updateStationlist();
        if (tableData.length !== null) {
            saveJsonFileToSD(currentStationFile, JSON.stringify(tableData, 0, 2));
        }
    };
    reader.onerror = function (ex) {
        console.log(ex);
    };
    reader.readAsText(file);
}
//----------------------------------------------------------------------------------------------------------------------------------------------------
// --------------------------------------------------------- TAB AUDIO PLAYER ------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------------------------------------

function playWebURL() { // Radio: button play - Enter a streamURL here....
    cmd.value = ''
    var theUrl =  resultstr3.value;
    theUrl = theUrl.replace(/%3d/g, '=') // %3d convert to =
    theUrl = theUrl.replace(/%21/g, '!') //
    theUrl = theUrl.replace(/%22/g, '"') //
    theUrl = theUrl.replace(/%23/g, '#') //
    theUrl = theUrl.replace(/%3f/g, '?') //
    theUrl = theUrl.replace(/%40/g, '@') //
    wsSend("webFileURL=" + theUrl)
}

//----------------------------------------------------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------- DLNA -----------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------------------------------------
var dlnaLevel = 0

function clearDLNAServerList(level){
    var select;
    switch(level){
            case 0:
                select = document.getElementById('server')
                select.options.length = 0;
                var option = new Option("Select a DLNA server here")
                select.appendChild(option);                                     // no break, fall through
            case 1:
                select = document.getElementById('level1')
                select.options.length = 0;
            case 2:
                select = document.getElementById('level2')
                select.options.length = 0;
            case 3:
                select = document.getElementById('level3')
                select.options.length = 0;
            case 4:
                select = document.getElementById('level4')
                select.options.length = 0;
            case 5:
                select = document.getElementById('level5')
                select.options.length = 0;
            case 6:
                select = document.getElementById('level6')
                select.options.length = 0;
            case 7:
                select = document.getElementById('level7')
                select.options.length = 0;
            case 8:
                select = document.getElementById('level8')
                select.options.length = 0;
    }
}

function addDLNAServer(val){
    console.log(val)
    var obj = JSON.parse(val);
    var select = document.getElementById('server')
    for(var i = 0; i < Object.keys(obj).length; i++){
        var option = new Option(obj[i].friendlyName, obj[i].srvId); // e.g. "Media Server, 1" (friendlyName, ServerIdx)
        console.log(obj[i].friendlyName, obj[i].srvId);
        select.appendChild(option);
    }
}

function show_DLNA_Content(val){
    var select
    if(dlnaLevel == 1) select = document.getElementById('level1')
    if(dlnaLevel == 2) select = document.getElementById('level2')
    if(dlnaLevel == 3) select = document.getElementById('level3')
    if(dlnaLevel == 4) select = document.getElementById('level4')
    if(dlnaLevel == 5) select = document.getElementById('level5')
    if(dlnaLevel == 6) select = document.getElementById('level6')
    if(dlnaLevel == 7) select = document.getElementById('level7')
    if(dlnaLevel == 8) select = document.getElementById('level8')
    if(select.options.length == 0){
        var option = new Option("Select level " + dlnaLevel.toString())
        select.appendChild(option);
    }
    console.log(val)
    var obj = JSON.parse(val);
    for(var i = 0; i < Object.keys(obj).length; i++){
        console.log(i)
        var objectId = obj[i].objectId
        var title = obj[i].title
        var itemURL = obj[i].itemURL
        var isAudio = obj[i].isAudio
        var itemSize = obj[i].itemSize
        var childCount = obj[i].childCount
        var duration = obj[i].dur

        var isDir
        if(itemURL== "?") isDir = true
        else              isDir = false

        var n = ""
        if(isDir){
            if(childCount != "0"){
                n = title.concat('\xa0\xa0', '\(' + childCount + '\)'); // more than one space
            }
            else {
                n = title
            }
        }
        else {
            if(duration[0] == '?'){
                n = title.concat('\xa0\xa0', '\(' + itemSize + '\)'); // more than one space
            }
            else {
                n = title.concat('\xa0\xa0', '\(' + duration + '\)'); // more than one space
            }
        }
        if(isAudio == "true"){
            var option = new Option(n, itemURL);
            option.style.color = "#38bdf8"
        }
        else{
            var option = new Option(n, objectId);
            if(!isDir){
                option.style.color = "#f87171"
            }
        }
        console.log(n, objectId);
        select.appendChild(option);
    }
}

function selectserver (presctrl) { // preset, select a server, root, level0
    wsSend('DLNA_getRoot=' + presctrl.value)
    clearDLNAServerList(1)
    dlnaLevel = 1
    console.log('DLNA_getContent=' + presctrl.value)
}
function select_l (presctrl, level) { // preset, select DLNA level
    var cmd = 'DLNA_getContent='
    var selectedText = presctrl.options[presctrl.selectedIndex].innerText;
    if (presctrl.value.startsWith("http")) { cmd = 'DLNA_playFile='; }
    wsSend(cmd + presctrl.value + "&" + selectedText)
    console.log(cmd + presctrl.value + "&" + selectedText)
    var nextLevel = level + 1
    if (nextLevel <= 8) clearDLNAServerList(nextLevel)
    dlnaLevel = nextLevel
}
// ----------------------------------- TAB Search Stations ------------------------------------

// global var
var countryallstations
var category

function open_RB_page() {
  var res = document.getElementById("RB_search").value;
  var url = "https://www.radio-browser.info/search?page=1&order=clickcount&reverse=true&hidebroken=true&name=" + res;
  window.open(url, "_blank");
}

function addStationsToGrid () {
    insertLastRow($('#CountryCode').val(), $('#rb_stationname').val(), $('#streamurl').val());
}

function loadJSON (path, success, error) {
    console.log(path)
    var xhr = new XMLHttpRequest()
    xhr.timeout = 4000; // time in milliseconds
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4) {
            if (xhr.status === 200) {
                success(JSON.parse(xhr.responseText))
            } else {
                error(xhr)
            }
        }
    }
    xhr.open('GET', path, true)
    xhr.ontimeout = (e) => {
      // XMLHttpRequest timed out. Do something here.
    }
    xhr.send()
}

const RB_MIRRORS = [
    'https://de2.api.radio-browser.info',
    'https://de1.api.radio-browser.info',
    'https://fi1.api.radio-browser.info'
];

function loadRadioBrowserJSON(endpoint, success, mirrorIdx = 0) {
    if (mirrorIdx >= RB_MIRRORS.length) {
        toastr.error("Radio Browser API mirrors unreachable.");
        return;
    }
    loadJSON(RB_MIRRORS[mirrorIdx] + endpoint, success, function() {
        loadRadioBrowserJSON(endpoint, success, mirrorIdx + 1);
    });
}

function selectcategory (presctrl) { // Tab Search: select a category
    if (presctrl.value == "bycountry")  { loadRadioBrowserJSON('/json/countries', gotCountries); category = "country"; }
    if (presctrl.value == "bylanguage") { loadRadioBrowserJSON('/json/languages?hidebroken=true&limit=100&reverse=true&order=stationcount', gotLanguages); category = "language"; }
    if (presctrl.value == "bytag")      { loadRadioBrowserJSON('/json/tags?hidebroken=true&limit=100&reverse=true&order=stationcount', gotTags); category = "tag"; }
}

function selectitem (presctrl) { // Tab Search: load stations for selected item
    if (category == "country")  loadRadioBrowserJSON('/json/stations/bycountrycodeexact/' + presctrl.value.substring(0, 2) + "?hidebroken=true&limit=500&order=votes&reverse=true", gotStations);
    if (category == "language") loadRadioBrowserJSON('/json/stations/bylanguage/' + encodeURIComponent(presctrl.value.substring(0, presctrl.value.lastIndexOf(" ")).trim()) + "?hidebroken=true&limit=500&order=votes&reverse=true", gotStations);
    if (category == "tag")      loadRadioBrowserJSON('/json/stations/bytag/' + encodeURIComponent(presctrl.value.substring(0, presctrl.value.lastIndexOf(" ")).trim()) + "?hidebroken=true&limit=500&order=votes&reverse=true", gotStations);
}

function getFlagEmoji(countryCode) {
    // Convert 2-letter ISO country code into flag emoji
    if (!countryCode) return "";
    const codePoints = countryCode
        .toUpperCase()
        .split('')
        .map(char => 0x1F1E6 + char.charCodeAt(0) - 'A'.charCodeAt(0));
    return String.fromCodePoint(...codePoints);
}

function validateStationname() {
    const inputField = document.getElementById("rb_stationname");
    const invalidChars = /[\\/:*?"<>|]/
    if (invalidChars.test(inputField.value)) { // If invalid characters are found, turn text red
        inputField.style.color = "#f87171";
    } else { // If all characters are valid, keep light text for dark theme
        inputField.style.color = "#f8fafc";
    }
}

function gotCountries (data) { // fill select countries
    var select = document.getElementById('item')
    var opt
    select.options.length = 1
    for (var i = 0; i < data.length; i++) {
        if (i < 2) continue
        // if(!data[i].iso_3166_1) continue
        // if(!data[i].name) continue
        // if(!data[i].stationcount) continue
        opt = document.createElement('OPTION')
        flag = getFlagEmoji(data[i].iso_3166_1)  // 🇵🇹
        const firstChar = data[i].iso_3166_1.charAt(0)
        if(firstChar === firstChar.toLowerCase()) continue; // only uppercases are valid, "DE" but not "de"
        opt.text = data[i].iso_3166_1 + "  " + flag + "  " + data[i].name + "  (" + data[i].stationcount + ")"
        select.add(opt)
    }
    console.log(data.uuid)
    var stations = document.getElementById('stations') // set stations to default
    stations.options.length = 1
    const options = Array.from(select.options);

    select.options.length = 0; // clear select
    options.forEach(option => select.appendChild(option));
    select.selectedIndex = 0; // set default
    const selectElement = document.getElementById("stations");
    selectElement.options.length = 0;
}

function gotLanguages (data) { // fill select countries
    var select = document.getElementById('item')
    var opt
    select.options.length = 1
    for (var i = 0; i < data.length; i++) {
        if (i < 2) continue
        opt = document.createElement('OPTION')
        const firstChar = data[i].name.charAt(0)
        if(firstChar === '#') continue; // # are not valid
        opt.text = data[i].name + "  (" + data[i].stationcount + ")"
        select.add(opt)
    }
    console.log(data.uuid)
    var stations = document.getElementById('stations') // set stations to default
    stations.options.length = 1
    const options = Array.from(select.options);

    select.options.length = 0; // clear select
    options.forEach(option => select.appendChild(option));
    select.selectedIndex = 0; // set default
    const selectElement = document.getElementById("stations");
    selectElement.options.length = 0;
}

function gotTags (data) { // fill select countries
    var select = document.getElementById('item')
    var opt
    select.options.length = 1
    for (var i = 0; i < data.length; i++) {
        if (i < 2) continue
        opt = document.createElement('OPTION')
        // const firstChar = data[i].name.charAt(0)
        // if(firstChar === '#') continue; // # are not valid
        opt.text = data[i].name + "  (" + data[i].stationcount + ")"
        select.add(opt)
    }
    console.log(data.uuid)
    var stations = document.getElementById('stations') // set stations to default
    stations.options.length = 1
    const options = Array.from(select.options);

    select.options.length = 0; // clear select
    options.forEach(option => select.appendChild(option));
    select.selectedIndex = 0; // set default
    const selectElement = document.getElementById("stations");
    selectElement.options.length = 0;
}


function gotStations (data) { // fill select stations
    const cc = document.getElementById('CountryCode')
    const it = document.getElementById('item')
    if(category === "country") cc.value = it.value.substring(0, 2)
    else cc.value = ''
    var select = document.getElementById('stations')
    var opt
    select.options.length = 1
    for (var i = 0; i < data.length; i++) {
        opt = document.createElement('OPTION')
        opt.text = data[i].name
        opt.value = i
        select.add(opt)
    }
    countryallstations = data
    // sort data
    const options = Array.from(select.options);
    options.sort((a, b) => a.text.localeCompare(b.text));
    options.forEach(option => {
        if (option.text.length > 70) {
            option.text = option.text.substring(0, 67) + '...'; // max length
        }
    });
    select.options.length = 0; // clear select
    options.forEach(option => select.appendChild(option));
    select.selectedIndex = 0; // set default
}

function selectstation () { // select a station
    var e = document.getElementById('stations')
    var value = e.options[e.selectedIndex].value
    var sturl = countryallstations[value].url_resolved || countryallstations[value].url
    console.log(value)
    console.log(sturl)
    var f = document.getElementById('streamurl')
    f.value = sturl
    var g = document.getElementById('favicon')
    var favi = countryallstations[value].favicon
    g.value = favi
    var h = document.getElementById('homepageurl')
    h.value = countryallstations[value].homepage
    scaleCanvasImage(favi)
    var j = document.getElementById('rb_stationname')
    j.value = countryallstations[value].name.trim()
    validateStationname()
}

function teststreamurl () { // Search: button play - enter a url to play from
    var theUrl = "stationURL=" + streamurl.value
    theUrl = theUrl.replace(/%3d/g, '=') // %3d convert to =
    theUrl = theUrl.replace(/%21/g, '!') //
    theUrl = theUrl.replace(/%22/g, '"') //
    theUrl = theUrl.replace(/%23/g, '#') //
    theUrl = theUrl.replace(/%3f/g, '?') //
    theUrl = theUrl.replace(/%40/g, '@') //
    wsSend(theUrl)
}

function scaleCanvasImage (url) {
    var canvas = document.getElementById('canvas')
    var ctx = canvas.getContext('2d')
    var src
    ctx.beginPath()
    ctx.rect(0, 0, canvas.width, canvas.height)
    ctx.fillStyle = 'white'
    ctx.fill()
    // var co = 'https://api.codetabs.com/v1/proxy?quest='
    // var co = 'https://corsproxy.io/?'
    var co = 'https://proxy.corsfix.com?'
    src = co + url
    var imgObj = new Image()
    imgObj.crossOrigin = 'anonymous'
    imgObj.src = src

    imgObj.onload = function() {
        var imgWidth = imgObj.width
        var imgHeight = imgObj.height
        var scaleX = 1
        var scaleY = 1
        if (imgWidth > canvas.width) scaleX = canvas.width / imgWidth
        if (imgHeight > canvas.height) scaleY = canvas.height / imgHeight
        var scale = scaleY
        if (scaleX < scaleY) scale = scaleX
        if (scale < 1) {
            imgHeight = imgHeight * scale
            imgWidth = imgWidth * scale
        }
        var dx = (canvas.width - imgWidth) / 2
        var dy = (canvas.height - imgHeight) / 2
        ctx.drawImage(imgObj, 0, 0, imgObj.width, imgObj.height, dx, dy, imgWidth, imgHeight)
    }

}

function refreshCanvas () {
    var g = document.getElementById('favicon')
    scaleCanvasImage(g.value)
    console.log('refresh')
}

function uploadCanvasImage () {
    var filename
    var sn = document.getElementById('rb_stationname')
    if (sn.value !== '') filename = sn.value + '.jpg'
    else {
        alert('no stationname given')
        return
    }
    var canvas = document.getElementById('canvas')
    var dataURL = canvas.toDataURL('image/jpeg')
    document.getElementById('hidden_data').value = dataURL
    var fd = new FormData(document.forms.form1)
    var theUrl = '/uploadfile?' + filename + '&version=' + Math.random()
    var xhr = new XMLHttpRequest()
    xhr.timeout = 4000; // time in milliseconds
    xhr.open('POST', theUrl, true)

    xhr.upload.onprogress = function (e) {
        if (e.lengthComputable) {
            var percentComplete = (e.loaded / e.total) * 100
            console.log(percentComplete + '% uploaded')
        }
    }
    xhr.onload = function () {
    }
    xhr.ontimeout = (e) => {
        // XMLHttpRequest timed out.
        alert(filename + ' not uploaded, timeout')
    }
    xhr.onreadystatechange = function () { // Call a function when the state changes.
        if (xhr.readyState === 4) {
            if(xhr.status === 200) alert(filename + ' successfully uploaded')
            else alert(filename + ' not successfully uploaded')
        }
    }
    xhr.send(fd)
}

function downloadCanvasImage () {
    var filename
    var sn = document.getElementById('rb_stationname')
    if (sn.value !== '') filename = sn.value + '.jpg'
    else filename = 'myimage.jpg'
    var lnk = document.createElement('a')
    var e // create an 'off-screen' anchor tag
    lnk.download = filename // the key here is to set the download attribute of the a tag
    lnk.href = canvas.toDataURL('image/jpeg')
    if (document.createEvent) { // create a 'fake' click-event to trigger the download
        e = document.createEvent('MouseEvents')
        e.initMouseEvent('click', true, true, window, 0, 0, 0, 0, 0, false, false, false, false, 0, null)
        lnk.dispatchEvent(e)
    } else if (lnk.fireEvent) {
        lnk.fireEvent('onclick')
    }
}
//----------------------------------------------------------------------------------------------------------------------------------------------------
// ------------------------------------------------------------  TAB Settings  -----------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------------------------------------

function getTimeZoneName() {
    return new Promise((resolve, reject) => {
        const xhr = new XMLHttpRequest();
        xhr.timeout = 2000; // timeout in ms
        xhr.open('GET', 'get_timeZoneName?version=' + Math.random(), true);
        xhr.onreadystatechange = function () {
            if (xhr.readyState === 4) {
                if (xhr.status === 200) {
                    const timeZoneName = xhr.responseText;
                    console.log("tzName=", timeZoneName);
                    resolve(timeZoneName); // Dissolve the promise with the value obtained
                } else {
                    console.log("xhr.status=", xhr.status);
                    reject(`Error: Status ${xhr.status}`); // Reject the promise if an error occurs
                }
            }
        };
        xhr.ontimeout = () => {
            console.log("timeout in getTimeZoneName()");
            reject("Error: Investigation of the request"); // Reject the promise if a timeout occurs
        };
        xhr.send();
    });
}

function setTimeZone(selectObject){
    var value = selectObject.value;
    var txt = selectObject.options[selectObject.selectedIndex].text;
    wsSend("set_timeZone=" + txt + "&" + value)
}

function fillTimeZoneSelect(timezones_json){
    const timezones = JSON.parse(timezones_json);
    const selectElement = document.getElementById('TimeZoneSelect');
    selectElement.innerHTML = "";
    timezones.forEach(([name, offset]) => {
        const option = document.createElement('option');
        option.value = offset;
        option.textContent = name;
        selectElement.appendChild(option);
    });
    getTimeZoneName().then((tzName) => {
        const selectElement = document.getElementById('TimeZoneSelect');
        for (let i = 0; i < selectElement.options.length; i++) {
            if (selectElement.options[i].text === tzName) {
                selectElement.selectedIndex = i;
                break;
            }
        }
    }).catch((error) => {
        console.error("Error when calling up the time zone name:", error);
    });
}

function getMyLocation() {
    return new Promise((resolve, reject) => {
        const xhr = new XMLHttpRequest();
        xhr.timeout = 2000; // timeout in ms
        xhr.open('GET', 'get_myLocation?version=' + Math.random(), true);
        xhr.onreadystatechange = function () {
            if (xhr.readyState === 4) {
                if (xhr.status === 200) {
                    const myLocation = xhr.responseText;
                    console.log("myLocation=", myLocation);
                    resolve(myLocation); // Dissolve the promise with the value obtained
                } else {
                    console.log("xhr.status=", xhr.status);
                    reject(`Error: Status ${xhr.status}`); // Reject the promise if an error occurs
                }
            }
        };
        xhr.ontimeout = () => {
            console.log("timeout in getMyLocation()");
            reject("Error: Investigation of the request"); // Reject the promise if a timeout occurs
        };
        xhr.send();
    });
}

function fillCitySelect(val) {
    var select = document.getElementById("CitySelect");
    select.innerHTML = "";
    cityList = JSON.parse(val);

    // -------------------------------------------------
    // Your own location as the first entry
    // -------------------------------------------------
    var option = document.createElement("option");
    option.value = -1;
    option.text = "Own location";
    select.appendChild(option);

    // -------------------------------------------------
    // Cities from the JSON list
    // -------------------------------------------------
    for (var i = 0; i < cityList.length; i++) {
        option = document.createElement("option");
        option.value = i;
        option.text = cityList[i][0];
        select.appendChild(option);
    }

    // select own location
    select.selectedIndex = 0;
    selectCity(select);

    getMyLocation().then((myLoc) => {
        const selectElement = document.getElementById('CitySelect');

        const parts = myLoc.split(/[&|]/);

        const loc  = parts[0];
        const lat  = parts[1];
        const long = parts[2];

        console.log("location=", loc, "lat=", lat, "long=", long)

        for (let i = 0; i < selectElement.options.length; i++) {
            if (selectElement.options[i].text === loc) {
                selectElement.selectedIndex = i;
                var longBox = document.getElementById("CityLong");
                var latBox  = document.getElementById("CityLat");
                var okBtn   = document.getElementById("btnCityOK");
                longBox.value = long;
                latBox.value = lat;
                if (i != 0){
                    longBox.disabled = true;
                    latBox.disabled  = true;
                    okBtn.disabled   = true;
                }
                else {
                    longBox.disabled = false;
                    latBox.disabled  = false;
                    okBtn.disabled   = false;
                }
                break;
            }
        }
    }).catch((error) => {
        console.error("Error when calling up the time zone name:", error);
    });
}

function selectCity(select) {
    var idx = parseInt(select.value);
    var longBox = document.getElementById("CityLong");
    var latBox  = document.getElementById("CityLat");
    var okBtn   = document.getElementById("btnCityOK");

    // -------------------------------------------------
    // own location
    // -------------------------------------------------
    if (idx == -1) {
        longBox.disabled = false;
        latBox.disabled = false;
        okBtn.disabled = false;
        return;
    }

    // -------------------------------------------------
    // city from the list
    // -------------------------------------------------
    var city = cityList[idx];
    if (!city) {
        return;
    }
    longBox.value = city[3];
    latBox.value  = city[2];
    // default values must not be changed
    longBox.disabled = true;
    latBox.disabled  = true;
    okBtn.disabled    = true;

    // send coordinates
    wsSend("set_location=" + city[0] + "&" + city[2] + "|" + city[3]);
}

function setOwnLocation() {
    var lat  = parseFloat(document.getElementById("CityLat").value);
    var long = parseFloat(document.getElementById("CityLong").value);

    if (isNaN(lat) || isNaN(long)) {
        alert("Please enter valid coordinates.");
        return;
    }

    if (lat < -90 || lat > 90) {
        alert("Latitude must be between -90 and 90.");
        return;
    }

    if (long < -180 || long > 180) {
        alert("Longitude must be between -180 and 180.");
        return;
    }

    wsSend("set_location=Own location" + "&" + lat + "|" + long);
}

function set_BTname(){
    var name = document.getElementById("BTname").value;
    wsSend("set_BTname=" + name);
}

function loadRingVolume(){
    const selectRingVolume = document.getElementById('selRingVolume');

    selectRingVolume.options.length = 0;
    for (let i = 0; i <= cur_volumeSteps; i++) {
        const option = document.createElement('option');
        option.value = i;
        option.textContent = i;
        if (i === 0) {
            option.selected = true; // Sets the default value
        }
        selectRingVolume.appendChild(option);
    }
}

function loadVolumeAfterAlarm(){
    const selectVolumeAfterAlarm = document.getElementById('selVolumeAfterAlarm');

    selectVolumeAfterAlarm.options.length = 0;
    for (let i = 0; i <= cur_volumeSteps; i++) {
        const option = document.createElement('option');
        option.value = i;
        option.textContent = i;
        if (i === 0) {
            option.selected = true; // Sets the default value
        }
        selectVolumeAfterAlarm.appendChild(option);
    }
}

function loadVolumeSteps(){
    wsSend('get_volumeSteps')
    const selectVolumeSteps = document.getElementById('selVolumeSteps');

    selectVolumeSteps.options.length = 0;
    for (let i = 21; i <= 255; i++) {
        const option = document.createElement('option');
        option.value = i;
        option.textContent = i;
        if (i === 21) {
            option.selected = true; // Sets the default value
        }
        selectVolumeSteps.appendChild(option);
    }
}

function showRingvolume(val){
    const selectedValueElement = document.getElementById('txtRingVolume');
    selectedValueElement.textContent = val;
    const selectRingVolume = document.getElementById('selRingVolume');
    selectRingVolume.selectedIndex = val;
}

function showVolumeAfterAlarm(val){ // _curVolume after alarm
    const selectedValueElement = document.getElementById('txtVolumeAfterAlarm');
    selectedValueElement.textContent = val;
    const selectVolumeAfterAlarm = document.getElementById('selVolumeAfterAlarm');
    selectVolumeAfterAlarm.selectedIndex = val;
}

function showVolumeSteps(val){
    const selectedValueElement = document.getElementById('txtVolumeSteps');
    selectedValueElement.textContent = val;
    const selectVolumeSteps = document.getElementById('selVolumeSteps');
    selectVolumeSteps.selectedIndex = val- 21;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------
// ------------------------------------------------------------    TAB Info    -----------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------------------------------------



//----------------------------------------------------------------------------------------------------------------------------------------------------
// ------------------------------------------------------------ TAB Remote Control--------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------------------------------------

function showMessage2(message) {
    console.log(message);
    // show the notification2 windows
    var notification2 = document.getElementById('notification2');
    notification2.textContent = message;
    notification2.style.display = 'block';
    // hide after 3 seconds
    setTimeout(function() {
        notification2.style.display = 'none';
    }, 3000);
}

function IRclick(btn){
  var id = "#ir_command_" + btn
  var val1 = $('#ir_command_C').val()
  $(id).val(val1)
  chIRcmd(btn)
}

function chIRcmd(btn){  // IR command, value changed
    var arrLen = 33
    var irArr = []
    var val1
    var ret = true
    for(i = 0; i < arrLen; i++){
        var id
        id = "#ir_command_" + i
        val1 = $(id).val().toString()
        irArr.push(val1)
        $(id).val(" ")
        $(id).val(val1)
        $(id).css("background-color", "#0f172a");
    }
    for (var i = 0; i < arrLen; i++) {
        for (var j = 0; j < irArr.length; j++) {
            if(irArr[i] == "-1") continue
            if(i != j && irArr[i] == irArr[j]){
                var id = "#ir_command_" + i
                if(irArr[j] != ""){
                    $(id).css("background-color", "#b45309")
                    ret = false
                }
            }
        }
    }
    if(btn == -1) return
    if(ret){
        var id = "#ir_command_" + btn
        console.log("set_IRcmd=" + $(id).val() + "&" + btn)
        wsSend("set_IRcmd=" + $(id).val() + "&" + btn)
    }
    IRupdateJSON(btn)
    return
}

function writeJSONToTable(jsonIrString) {
    // console.log(jsonIrString)
    if (!jsonIrString) {
        console.error("No JSON available for a return writing.");
        return;
    }
    const data = JSON.parse(jsonIrString);
        data.forEach(item => {
        const keys = Object.keys(item); // Get object keys (e.g. "0", "label")
        const number = keys[0];         // First key (e.g. "0", "10", "20")
        const command = item[number];   // Command value
        ir_arr[number] = command
        const label = item["label"];    // Button label
        // Write the command back to the corresponding input field
        const inputField = document.getElementById(`ir_command_${number}`);
        if (inputField) {
            inputField.value = command;
        }
        // Write the label back into the table
        const labelCell = inputField?.parentElement?.nextElementSibling;
        // if (labelCell) {
        //     labelCell.textContent = label;
        // }
    });
}


function getTableDataAsJSON(tableId) { // make a JSON string from IR table
    const table = document.getElementById(tableId);
    if (!table) {
        console.error(`Table with the ID ${tableId} not found.`);
        return;
    }
    const rows = table.getElementsByTagName('tr');
    const data = [];
    for (let i = 0; i < rows.length; i++) { // with header
        var cells;
        if(i == 0) cells = rows[i].getElementsByTagName('th'); // header
        else       cells = rows[i].getElementsByTagName('td');
        if (cells.length > 0) {
            // First group: First column and command/label 1
            const number1 = cells[0].textContent.trim();
            const command1 = document.getElementById(`ir_command_${number1}`)?.value || "";
            const label1 = cells[2].textContent.trim();
            if (command1 && label1) {
                const obj1 = {};
                obj1[number1] = command1;
                obj1["label"] = label1;
                data.push(obj1);
            }
            // Second group: Fourth column and command/label 2
            const number2 = cells[3].textContent.trim();
            const command2 = document.getElementById(`ir_command_${number2}`)?.value || "";
            const label2 = cells[5].textContent.trim();
            if (command2 && label2) {
                const obj2 = {};
                obj2[number2] = command2;
                obj2["label"] = label2;
                data.push(obj2);
            }
            // Third group: sixth column and command/label 3
            const number3 = cells[6]?.textContent.trim() || "";
            const command3 = document.getElementById(`ir_command_${number3}`)?.value || "";
            const label3 = cells[8]?.textContent.trim() || "";
            if (command3 && label3) {
                const obj3 = {};
                obj3[number3] = command3;
                obj3["label"] = label3;
                data.push(obj3);
            }
            // Fourth group: eighth column and command/label 4
            const number4 = cells[9]?.textContent.trim() || "";
            const command4 = document.getElementById(`ir_command_${number4}`)?.value || "";
            const label4 = cells[11]?.textContent.trim() || "";
            if (command4 && label4) {
                const obj4 = {};
                obj4[number4] = command4;
                obj4["label"] = label4;
                data.push(obj4);
            }
        }
    }
    return JSON.stringify(data, null, 2); // Format Json (more beautiful edition)
}

function IRupdateJSON(btnNr){
    irButtonsJson = getTableDataAsJSON("ir_table");
    const jsonObject = JSON.parse(irButtonsJson);
    let result = null;
        jsonObject.forEach(item => {
            let str = String(btnNr);
            if (item[str]) {
            result = item[str];
        }
    });
    if(result == ir_arr[btnNr]) return;
    console.log(irButtonsJson);
    saveJsonFileToSD("/ir_buttons.json", irButtonsJson);
    showMessage2('IR button has been successfully modified.');
}

function saveIRbuttons_json(){ // to PC
    // Create a blob with the content
    irButtonsJson = getTableDataAsJSON("ir_table");
    const blob = new Blob([irButtonsJson], { type: 'application/json' });

    // Create an invisible link to download the file
    const link = document.createElement('a');
    link.href = window.URL.createObjectURL(blob);
    link.download = 'ir_buttons.json';

    // Add link element to document, simulate click and remove it again
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
}

function loadIRbuttons_json(event){ // from PC
    var file = event[0]
    var reader = new FileReader()
    reader.onload = function (event) {
        var jsonIrString = event.target.result
        console.log(jsonIrString);
        writeJSONToTable(jsonIrString)
        saveJsonFileToSD("/ir_buttons.json", jsonIrString);  // save modified data
    }
    reader.onerror = function (ex) {
        console.log(ex)
    }
    reader.readAsText(file)
}

//----------------------------------------------------------------------------------------------------------------------------------------------------
// ------------------------------------------------------------ TAB KCX_BT_Emitter--------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------------------------------------

function show_BT_memItems(jsonstr){
    console.log('KCX MEM', jsonstr)
    var jsonData = JSON.parse(jsonstr)
    for (var i = 0; i < jsonData.length; i++) {
        document.getElementsByName('bt_addr')[i].value = jsonData[i].addr
        document.getElementsByName('bt_name')[i].value = jsonData[i].name
    }
}

function addScannedName(i){
    var scannedName
    if(i == 0) scannedName = document.getElementsByName('bt_scan_name')[i].value;
    if(i == 1) scannedName = document.getElementsByName('bt_scan_name')[i].value;
    if(i == 2) scannedName = document.getElementsByName('bt_scan_name')[i].value;
    console.log("scannedName", scannedName)
    if(scannedName === ""){
        alert("chosen BT name is empty")
        return
    }
    for (var a = 0; a < 10; a++) {
        if(scannedName === document.getElementsByName('bt_name')[a].value){
            alert("BT name \"" + scannedName + "\" already exists in the list")
            return
        }
    }
    wsSend('KCX_BT_addName=' + scannedName)
}

function addScannedAddr(i){
    var scannedAddr
    if(i == 0) scannedAddr = document.getElementsByName('bt_scan_addr')[i].value;
    if(i == 1) scannedAddr = document.getElementsByName('bt_scan_addr')[i].value;
    if(i == 2) scannedAddr = document.getElementsByName('bt_scan_addr')[i].value;
    console.log("scannedAddr", scannedAddr)
    if(scannedAddr === ""){
        alert("chosen MAC address is empty")
        return
    }
    for (var a = 0; a < 10; a++) {
        if(scannedAddr === document.getElementsByName('bt_addr')[a].value){
            alert("MAC address \"" + scannedAddr + "\" already exists in the list")
            return
        }
    }
    wsSend('KCX_BT_addAddr=' + scannedAddr)
}

function show_BT_scannedItems(jsonstr){
    console.log('KCX_BT_SCANNED', jsonstr)
    var jsonData = JSON.parse(jsonstr)
    for (var i = 0; i < jsonData.length; i++) {
        document.getElementsByName('bt_scan_name')[i].value = jsonData[i].name
        document.getElementsByName('bt_scan_addr')[i].value = jsonData[i].addr
    }
}

function clear_BT_memItems(){
    for (var i = 0; i < 10; i++) {
        document.getElementsByName('bt_addr')[i].value = ""
        document.getElementsByName('bt_name')[i].value = ""
    }
    wsSend('KCX_BT_clearItems')
}
//----------------------------------------------------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------- TAB About ------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------------------------------------
let terminal;
let lineBuffer = [];
let currentLine = '';
let autoScrollEnabled = true;
let overwriteLine = false;

let termRenderQueued = false;

function ansiToHtml(text) {
  return text
    .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
    .replace(/\x1b\[30m/g, '<span class="ansi-black">')
    .replace(/\x1b\[31m/g, '<span class="ansi-red">')
    .replace(/\x1b\[32m/g, '<span class="ansi-green">')
    .replace(/\x1b\[33m/g, '<span class="ansi-yellow">')
    .replace(/\x1b\[34m/g, '<span class="ansi-blue">')
    .replace(/\x1b\[35m/g, '<span class="ansi-magenta">')
    .replace(/\x1b\[36m/g, '<span class="ansi-cyan">')
    .replace(/\x1b\[37m/g, '<span class="ansi-white">')
    .replace(/\x1b\[38;5;130m/g, '<span class="ansi-brown">')
    .replace(/\x1b\[38;5;214m/g, '<span class="ansi-orange">')
    .replace(/\x1b\[0m/g, '</span>');
}

function renderTerminalNow() {
    termRenderQueued = false;
    if (!terminal || terminal.style.display === 'none') return;
    terminal.innerHTML = lineBuffer.map(line => `<div>${ansiToHtml(line)}</div>`).join('');
    if (autoScrollEnabled) terminal.scrollTop = terminal.scrollHeight;
}

window.onload = function () {
    terminal = document.getElementById("terminal");
    const imageContainer = document.getElementById("imageContainer");

    terminal.addEventListener('scroll', function () {
        autoScrollEnabled = (terminal.scrollTop + terminal.clientHeight >= terminal.scrollHeight - 10);
    });

    window.toggleTerminalChanged = function (checkbox) {
        const showTerminal = checkbox.checked;
        webTerminalOn = showTerminal;
        terminal.style.display = showTerminal ? "block" : "none";
        imageContainer.style.display = showTerminal ? "none" : "block";
        wsSend("set_terminal=" + (showTerminal ? "1" : "0"));
        if (showTerminal) renderTerminalNow();
    };
};

function appendToTerminal(text) {
    for (let i = 0; i < text.length; i++) {
        const char = text[i];
        if (char === '\n') {
            if (currentLine !== '') { lineBuffer.push(currentLine); currentLine = ''; }
            lineBuffer.push('');
            overwriteLine = false;
        } else if (char === '\r') {
            overwriteLine = true;
        } else {
            if (overwriteLine) { currentLine = char; overwriteLine = false; }
            else { currentLine += char; }
        }
    }
    if (currentLine !== '') {
        if (lineBuffer.length === 0) lineBuffer.push(currentLine);
        else if (overwriteLine) lineBuffer[lineBuffer.length - 1] = currentLine;
        else lineBuffer[lineBuffer.length - 1] += currentLine;
        currentLine = '';
    }
    if (lineBuffer.length > 600) lineBuffer = lineBuffer.slice(-600);
    if (terminal && terminal.style.display !== 'none' && !termRenderQueued) {
        termRenderQueued = true;
        requestAnimationFrame(renderTerminalNow);
    }
}
</script>

<body id="BODY">
<div id="content" >
    <!-- ~~~~~~~~~~~~~~~~~~~~~~ hidden div ~~~~~~~~~~~~~~~~~~~~~~-->
    <div id="preloaded-images">

        <img data-src="SD/common/WebRadioUI.jpg"             >
    </div>

    <div id="dialog">
        <table>
            <tr>
                <td> Fav </td>
                <td> <input type="checkbox" id="chkHide"></td>
            </tr>
            <tr>
                <td>  Cy  </td>
                <td> <input type="text" id="txtCy" size="100"></td>
            </tr>
            <tr>
                <td>  StationName  </td>
                <td> <input type="text" id="txtStationName" size="100"></td>
            </tr>
            <tr>
                <td>  StreamURL  </td>
                <td> <input type="text" id="txtStreamURL" size="100"></td>
            </tr>
        </table>
    </div>
    <!-- ~~~~~~~~~~~~~~~~~~~~ hidden div end ~~~~~~~~~~~~~~~~~~~~~~-->

<!--===============================================================================================================================================-->
    <div style="height: 66px; display: flex; padding-right: 0; margin-left: 25px;">
        <div style="flex: 0 0 480px;">
            <img id="btn1" src="SD/png/Radio_Yellow.png" alt="radio" onclick="showTab1()">
            <img id="btn2" src="SD/png/Station_Green.png" alt="station" onclick="showTab2()">
            <img id="btn3" src="SD/png/MP3_Green.png" alt="mp3" onclick="showTab3()">
            <img id="btn4" src="SD/png/Button_DLNA_Green.png" alt="mp3" onclick="showTab4()">
            <img id="btn5" src="SD/png/Search_Green.png" alt="search" onclick="showTab5()">
            <img id="btn6" src="SD/png/Settings_Green.png" alt="settings" onclick="showTab6()">
            <img id="btn7" src="SD/png/About_Green.png" alt="info" onclick="showTab7()">
        </div>
         <div style="text-align: right; flex: 1; padding-right: 14px; line-height: 1.15;">
            <div style="font-size: 32px; font-weight: 800; color: #38bdf8; letter-spacing: 0.5px;">WebRadio OS <span style="font-size: 15px; color: #4ade80; font-weight: 700;">v6.7</span><span id="wsStatusBadge" class="ws-badge ws-warn">Connecting...</span></div>
         <div style="font-size: 13px; color: #fbbf24; font-weight: 600;">ESP32-P4 4.3&quot; Touch &bull; Vijay Hibbare &bull; <a href="mailto:vijay_hibbare@yahoo.co.in" style="color: #7dd3fc; text-decoration: none;">vijay_hibbare@yahoo.co.in</a></div>
        </div>
    </div>
    <hr>
<!--===============================================================================================================================================-->
<!--=================================================================== R A D I O =================================================================-->
<!--===============================================================================================================================================-->
<div id="tab-content1">
    <div class="radio-grid">

        <!-- Station selection -->
        <section class="radio-card radio-card-wide">
            <h3><span class="radio-heading-icon">♫</span> Radio station</h3>

            <div class="radio-stack">
                <div style="display:flex; align-items:center; gap:10px; flex-wrap:wrap;">
                    <label for="countrySelect" style="min-width:128px; color:#fbbf24; font-weight:600;">Country / List:</label>
                    <select class="boxstyle" onchange="handleCountrySelect(this)" id="countrySelect" style="flex:1; min-width:220px;">
                        <option value="/Stations/AIR.json">Loading countries...</option>
                    </select>
                </div>

                <div class="radio-station-select">
                    <div class="radio-nav-buttons">
                        <img src="SD/png/Button_Previous_Green.png" alt="previous"
                             onmousedown="this.src='SD/png/Button_Previous_Yellow.png'"
                             ontouchstart="this.src='SD/png/Button_Previous_Yellow.png'"
                             onmouseup="this.src='SD/png/Button_Previous_Green.png'"
                             ontouchend="this.src='SD/png/Button_Previous_Green.png'"
                             onmouseleave="this.src='SD/png/Button_Previous_Green.png'"
                             onclick="wsSend('prev_station')">

                        <img src="SD/png/Button_Next_Green.png" alt="next"
                             onmousedown="this.src='SD/png/Button_Next_Yellow.png'"
                             ontouchstart="this.src='SD/png/Button_Next_Yellow.png'"
                             onmouseup="this.src='SD/png/Button_Next_Green.png'"
                             ontouchend="this.src='SD/png/Button_Next_Green.png'"
                             onmouseleave="this.src='SD/png/Button_Next_Green.png'"
                             onclick="wsSend('next_station')">
                    </div>

                    <select class="boxstyle" onchange="handleStation(this)" id="preset">
                        <option value="-1">Select a station here</option>
                    </select>
                </div>

                <div style="display:flex; align-items:center; gap:8px; flex-wrap:wrap;">
                    <input type="text" class="boxstyle" id="worldSearchInput"
                           placeholder="Search stations across all countries (e.g. BBC, Jazz, Vividh)..."
                           onkeydown="if(event.key==='Enter') runWebWorldSearch();"
                           style="flex:1; min-width:220px;">
                    <button type="button" class="button_120x30 buttonblue" style="margin:0;" onclick="runWebWorldSearch()">Search World</button>
                    <button type="button" class="button_120x30" style="min-width:74px; margin:0; background:#334155; border-color:#64748b;" onclick="clearWebWorldSearch()">Clear</button>
                </div>
                <div id="worldSearchResults" style="display:none; max-height:220px; overflow-y:auto; background:#0f172a; border:1px solid #38bdf8; border-radius:8px;"></div>
            </div>
        </section>

        <!-- Station logo and equalizer -->
        <section class="radio-card radio-card-wide">
            <h3><span class="radio-heading-icon">♫</span> Station &amp; sound</h3>

            <div class="radio-station-content">
                <div id="div-logo">
                    <img id="label-logo" src="SD/common/unknown.png" alt="Station logo"
                         onclick="wsSend('homepage')">
                </div>

                <div id="div-tone-s">
                    <div class="radio-equalizer">
                        <label class="sdr_lbl_left" for="HighPass">High:</label>
                        <div class="slidecontainer">
                            <input type="range" min="0" max="24" value="12" id="HighPass"
                                   onmouseup="slider_HP_mouseUp()"
                                   ontouchend="slider_HP_mouseUp()"
                                   oninput="slider_HP_change()">
                        </div>
                        <label id="label_HP_value" class="sdr_lbl_right">0</label>
                        <label class="sdr_lbl_measure">dB</label>

                        <label class="sdr_lbl_left" for="BandPass">Band:</label>
                        <div class="slidecontainer">
                            <input type="range" min="0" max="24" value="12" id="BandPass"
                                   onmouseup="slider_BP_mouseUp()"
                                   ontouchend="slider_BP_mouseUp()"
                                   oninput="slider_BP_change()">
                        </div>
                        <label id="label_BP_value" class="sdr_lbl_right">0</label>
                        <label class="sdr_lbl_measure">dB</label>

                        <label class="sdr_lbl_left" for="LowPass">Low:</label>
                        <div class="slidecontainer">
                            <input type="range" min="0" max="24" value="12" id="LowPass"
                                   onmouseup="slider_LP_mouseUp()"
                                   ontouchend="slider_LP_mouseUp()"
                                   oninput="slider_LP_change()">
                        </div>
                        <label id="label_LP_value" class="sdr_lbl_right">0</label>
                        <label class="sdr_lbl_measure">dB</label>

                        <label class="sdr_lbl_left" for="Balance">Balance:</label>
                        <div class="slidecontainer">
                            <input type="range" min="-16" max="16" value="0" id="Balance"
                                   onmouseup="slider_BAL_mouseUp()"
                                   ontouchend="slider_BAL_mouseUp()"
                                   oninput="slider_BAL_change()">
                        </div>
                        <label id="label_BAL_value" class="sdr_lbl_right">0 / 0</label>
                        <label class="sdr_lbl_measure">dB</label>
                    </div>
                </div>
            </div>
        </section>

        <!-- Volume and current track / status -->
        <section class="radio-card radio-card-wide">
            <h3><span class="radio-heading-icon">🔊</span> Playback</h3>

            <div class="radio-volume-row">
                <div class="radio-volume-buttons">
                    <img src="SD/png/Button_Volume_Down_Blue.png" alt="Vol_down"
                         onmousedown="this.src='SD/png/Button_Volume_Down_Yellow.png'"
                         ontouchstart="this.src='SD/png/Button_Volume_Down_Yellow.png'"
                         onmouseup="this.src='SD/png/Button_Volume_Down_Blue.png'"
                         ontouchend="this.src='SD/png/Button_Volume_Down_Blue.png'"
                         onmouseleave="this.src='SD/png/Button_Volume_Down_Blue.png'"
                         onclick="wsSend('downvolume')">

                    <img src="SD/png/Button_Volume_Up_Blue.png" alt="Vol_up"
                         onmousedown="this.src='SD/png/Button_Volume_Up_Yellow.png'"
                         ontouchstart="this.src='SD/png/Button_Volume_Up_Yellow.png'"
                         onmouseup="this.src='SD/png/Button_Volume_Up_Blue.png'"
                         ontouchend="this.src='SD/png/Button_Volume_Up_Blue.png'"
                         onmouseleave="this.src='SD/png/Button_Volume_Up_Blue.png'"
                         onclick="wsSend('upvolume')">

                    <img id="Mute" src="SD/png/Button_Mute_Green.png" alt="Mute"
                         onmousedown="this.src='SD/png/Button_Mute_Yellow.png'"
                         ontouchstart="this.src='SD/png/Button_Mute_Yellow.png'"
                         onmouseup="this.src='SD/png/Button_Mute_Green.png'"
                         ontouchend="this.src='SD/png/Button_Mute_Green.png'"
                         onmouseleave="this.src='SD/png/Button_Mute_Green.png'"
                         onclick="wsSend('set_mute')">
                </div>

                <input type="text" class="boxstyle" id="cmd" placeholder="Waiting....">
            </div>
        </section>

        <!-- Stream URL -->
        <section class="radio-card radio-card-wide">
            <h3><span class="radio-heading-icon">🌐</span> Add radio stream</h3>

            <div class="radio-input-action">
                <input type="text" class="boxstyle" id="station"
                       placeholder="Enter a stream URL here.... , for authentication streamURL|username|password">

                <div class="radio-image-button">
                    <img src="SD/png/Button_Ready_Blue.png" alt="Apply station"
                         onmousedown="this.src='SD/png/Button_Ready_Yellow.png'"
                         ontouchstart="this.src='SD/png/Button_Ready_Yellow.png'"
                         onmouseup="this.src='SD/png/Button_Ready_Blue.png'"
                         ontouchend="this.src='SD/png/Button_Ready_Blue.png'"
                         onmouseleave="this.src='SD/png/Button_Ready_Blue.png'"
                         onclick="setstation()">
                </div>
            </div>
        </section>

        <!-- Test / result -->
        <section class="radio-card radio-card-wide">
            <h3><span class="radio-heading-icon">ⓘ</span> Stream test / information</h3>

            <div class="radio-input-action">
                <input type="text" class="boxstyle" id="resultstr1" placeholder="Test....">

                <div class="radio-image-button">
                    <img src="SD/png/Button_Test_Green.png" alt="Test"
                         onmousedown="this.src='SD/png/Button_Test_Yellow.png'"
                         ontouchstart="this.src='SD/png/Button_Test_Yellow.png'"
                         onmouseup="this.src='SD/png/Button_Test_Green.png'"
                         ontouchend="this.src='SD/png/Button_Test_Green.png'"
                         onmouseleave="this.src='SD/png/Button_Test_Green.png'"
                         onclick="test()">
                </div>
            </div>
        </section>

       <footer class="radio-footer">
            <strong style="color:#fbbf24;">All India Radio (Akashvani):</strong>
            Daily-updated directory of national &amp; regional AIR live streams, state/language listings, and EPG programme guides at
            <a target="_blank" rel="noopener noreferrer" href="https://github.com/codito/akashvani">codito/akashvani</a>.
        </footer>

    </div>
</div>
<!--===============================================================================================================================================-->
<!--============================================================= S T A T I O N S =================================================================-->
<!--===============================================================================================================================================-->
    <div id="tab-content2">
            <div id="notification1" class="notification1"></div>
                <div style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 10px; flex-wrap: wrap; gap: 8px;">
                <div style="display: flex; align-items: center; gap: 10px; flex-wrap: wrap;">
                    <span>Country / List:</span>
                    <select class="boxstyle" id="countrySelectTab2" onchange="handleCountrySelect(this)" style="min-width: 210px;"></select>
                    <strong id="activeStationFileLbl" style="color: #38bdf8; font-size: 13px;">/Stations/AIR.json</strong>
                </div>
                <div style="display: flex; align-items: center; gap: 10px;">
                    <button class="button_120x30 button_sync" onclick="triggerStationSync()" title="Fetch latest country lists from Radio Browser API">Sync Radio Browser</button>
                    <span id="sync_status_tab2" class="sync-status-badge">Idle</span>
                </div>
            </div>
            <div id="sync_info_tab2" style="display:flex; flex-wrap:wrap; gap:6px 18px; padding:8px 12px; margin-bottom:10px; background:#0f172a; border:1px solid #334155; border-radius:8px; font-size:13px; color:#cbd5e1;">
                Loading sync stats...
            </div>
            <div class="stations-container" style="height: 480px; box-sizing: border-box;">
                <table class="stations-table" id="stationsTable">
                    <thead>
                        <tr class="stations_tr">
                            <th class="stations-th" style="text-align: center;">Fav</th>
                            <th class="stations-th" style="text-align: center;">Cy</th>
                            <th class="stations-th">Station Name</th>
                            <th class="stations-th">Stream URL</th>
                        </tr>
                    </thead>
                    <tbody class="stations-tbody">
                        <!-- Rows are populated dynamically -->
                    </tbody>
                </table>
            </div>

            <!-- Context Menu -->
            <div id="contextMenu" class="context-menu">
                <div class="context-menu-item" onclick="insertRow(0)">Insert line above</div>
                <div class="context-menu-item" onclick="insertRow(1)">Insert line below</div>
                <div class="context-menu-item" onclick="deleteRow()">Cut row</div>
            </div>

            <div style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 0px;">
                <p style="flex: 1; min-width: 140px; padding: 0; margin: 0; color: #94a3b8;" id="stationInfo"></p>
                <div style="display: flex; justify-content: center; gap: 10px; flex: 2;">
                    <button class="button_120x30 buttonblue" onclick="saveStations_json()" title="Download backup JSON">Save</button>
                    <button class="button_120x30 buttonblue"
                            onclick="javascript:document.getElementById('file1').click();"
                            title="Upload stations JSON to active list">Load
                    </button>
                </div>
            </div>

            <input id="file1" type="file" accept="application/json" style="visibility: hidden;
                             width: 0px;" onchange="loadStations_json(this.files);">
    </div>
<!--===============================================================================================================================================-->
<!--====================================================== P L A Y E R ============================================================================-->
<!--===============================================================================================================================================-->
    <div id="tab-content3">
        <div class="container" id="filetreeContainer">
            <fieldset>
                <legend> SD Card Files &amp; Folders </legend>
                <div class="sd-toolbar">
                    <button type="button" class="button_120x30 buttongreen"
                            onclick="sdCreateFolderBtn()">+ New Folder</button>
                    <button type="button" class="button_120x30 buttonblue"
                            onclick="sdRenameBtn()">Rename</button>
                    <button type="button" class="button_120x30 buttonred"
                            onclick="sdDeleteBtn()">Delete</button>
                    <button type="button" class="button_120x30 buttonblue"
                            onclick="document.getElementById('audioPlayer_File').click();">Upload</button>
                    <button type="button" class="button_120x30"
                            style="background:#334155;border-color:#64748b;"
                            onclick="sdRefreshBtn()">Refresh</button>
                    <span id="sdSelectedPath" class="sd-path-pill">/</span>
                </div>
                <div class="filetree-container">
                    <div id="filebrowser">
                        <div id="audioFileTree"></div>
                    </div>
                </div>
                <hr>
                <div style="height: 66px; display: flex;">
                    <div style="flex:1;">
                        <input type="text" class="boxstyle" style="width: calc(100% - 8px);"
                               id="resultstr3" placeholder="Your WebFile-URL....">
                    </div>
                    <div style="flex: 0 0 2px;">
                    </div>
                    <div style="flex: 0 0 42px;">
                        <img src="SD/png/Button_Ready_Blue.png" alt="Upload" title="PLAY WEBFILE"
                            style="width: 42px; height: auto;"
                            onmousedown="this.src='SD/png/Button_Ready_Yellow.png'"
                            ontouchstart="this.src='SD/png/Button_Ready_Yellow.png'"
                            onmouseup="this.src='SD/png/Button_Ready_Blue.png'"
                            ontouchend="this.src='SD/png/Button_Ready_Blue.png'"
                            onclick="playWebURL()">
                    </div>
                    <div style="flex: 0 0 42px;">
                        <img src="SD/png/Button_Upload_Blue.png" alt="Upload" title="UPLOAD TO SD FOLDER"
                            style="width: 98%; height: auto;"
                            onmousedown="this.src='SD/png/Button_Upload_Yellow.png'"
                            ontouchstart="this.src='SD/png/Button_Upload_Yellow.png'"
                            onmouseup="this.src='SD/png/Button_Upload_Blue.png'"
                            ontouchend="this.src='SD/png/Button_Upload_Blue.png'"
                            onclick="javascript:document.getElementById('audioPlayer_File').click();">
                    </div>
                    <div style="flex: 0 0 42px;">
                        <img src="SD/png/Button_Stop_Blue.png" alt="Pause" title="STOP"
                            style="width: 98%; height: auto;"
                            onmousedown="this.src='SD/png/Button_Stop_Yellow.png'"
                            ontouchstart="this.src='SD/png/Button_Stop_Yellow.png'"
                            onmouseup="this.src='SD/png/Button_Stop_Blue.png'"
                            ontouchend="this.src='SD/png/Button_Stop_Blue.png'"
                            onclick="wsSend('stopfile');">
                    </div>
                    <div style="flex: 0 0 42px;">
                        <img src="SD/png/Button_Pause_Resume_Blue.png" alt="Pause Resume" title="PAUSE / RESUME"
                            style="width: 98%; height: auto;"
                            onmousedown="this.src='SD/png/Button_Pause_Resume_Yellow.png'"
                            ontouchstart="this.src='SD/png/Button_Pause_Resume_Yellow.png'"
                            onmouseup="this.src='SD/png/Button_Pause_Resume_Blue.png'"
                            ontouchend="this.src='SD/png/Button_Pause_Resume_Blue.png'"
                            onclick="wsSend('pause_resume');" />
                    </div>
                </div>
                <div id="explorerUploadProgress" class="progress-bar" role="progressbar"> </div>
                <form method="post" accept-charset="utf-8" name="form2">
                    <input id="audioPlayer_File" type="file" style="visibility: hidden; width: 0px;"
                    name="audio" onchange="uploadFile(this.files);">
                </form>
            </fieldset>
        </div>
    </div>

<!--===============================================================================================================================================-->
<!--=======================================================  D L N A  =============================================================================-->
<!--===============================================================================================================================================-->
    <div id="tab-content4">
        <center>
            <div style="flex: 0 0 calc(100% - 0px);">
                <select class="boxstyle" style="width: 100%;" onchange="selectserver(this)" id="server">
                    <option value="-1">Select a DLNA Server here</option>
                </select>
                <select class="boxstyle" style="width: 100%; margin-top: 5px;" onchange="select_l(this, 1)" id="level1">
                    <option value="-1"> </option>
                </select>
                <select class="boxstyle" style="width: 100%; margin-top: 5px;" onchange="select_l(this, 2)" id="level2">
                    <option value="-1"> </option>
                </select>
                <select class="boxstyle" style="width: 100%; margin-top: 5px;" onchange="select_l(this, 3)" id="level3">
                    <option value="-1"> </option>
                </select>
                <select class="boxstyle" style="width: 100%; margin-top: 5px;" onchange="select_l(this, 4)" id="level4">
                    <option value="-1"> </option>
                </select>
                <select class="boxstyle" style="width: 100%; margin-top: 5px;" onchange="select_l(this, 5)" id="level5">
                    <option value="-1"> </option>
                </select>
                <select class="boxstyle" style="width: 100%; margin-top: 5px;" onchange="select_l(this, 6)" id="level6">
                    <option value="-1"> </option>
                </select>
                <select class="boxstyle" style="width: 100%; margin-top: 5px;" onchange="select_l(this, 7)" id="level7">
                    <option value="-1"> </option>
                </select>
                <select class="boxstyle" style="width: 100%; margin-top: 5px;" onchange="select_l(this, 8)" id="level8">
                    <option value="-1"> </option>
                </select>
            </div>
        </center>

        <div class="container" hidden>
            <fieldset>
                <legend> DLNA </legend>
                <div class="filetree-container">
                    <div>
                        <div id="dlnaFileTree"></div>
                    </div>
                </div>
                <hr>
                <div style="height: 66px; display: flex;">
                    <div style="flex:1;">
                        <input type="text" class="boxstyle" style="width: calc(100% - 8px);"
                               id="resultstr4" placeholder="Waiting for a command....">
                    </div>
                    <div style="flex: 0 0 2px;">
                    </div>
                </div>
            </fieldset>
        </div>

    </div>
<!--===============================================================================================================================================-->
<!--=======================================================  S E A R C H ==========================================================================-->
<!--===============================================================================================================================================-->
    <div id="tab-content5">
        <div style="display: inline-block; width: 400px;">
          This service is provided by
          <a target="_blank" href="http://www.radio-browser.info/">Community Radio Browser</a>
        </div>
        <div style="display: inline-block; padding-right: 0px; width: calc(100% - 480px);">
          <input class="boxstyle" style="width: 100%;" type="text" id="RB_search" placeholder="search..." onkeypress="if(event.key === 'Enter') open_RB_page()">
        </div>
        <div style="display: flex; margin-top: 5px;">
            <div style="flex: 0 0 calc(100% - 66px);">
                <select class="boxstyle" style="width: 100%;" onchange="selectcategory(this)" id="category">
                    <option value="-1">Select a category</option>
                    <option value="bycountry">By country</option>
                    <option value="bylanguage">By language</option>
                    <option value="bytag">By tag</option>
                </select>
                <select class="boxstyle" style="width: 100%; margin-top: 5px;" onchange="selectitem(this)" id="item">
                    <option value="-1">Select a item here</option>
                </select>
                <select class="boxstyle" style="width: 100%; margin-top: 5px;" onchange="selectstation(this)" id="stations">
                    <option value="-1">Select a station here</option>
                </select>
            </div>
        </div>
        <hr>
        <div style="display: flex;">
            <div style="flex: 0 0 calc(100% - 66px); height: 66px;">
                StreamURL
                <input type="text" class="boxstyle" style="width: calc(100% - 8px);"
                id="streamurl" placeholder="StreamURL">
            </div>
             <div style="flex: 2 0 42px;">
                <img src="SD/png/Button_Ready_Blue.png" alt="Vol_up"
                    style="width: 98%; height: auto;"
                    onmousedown="this.src='SD/png/Button_Ready_Yellow.png'"
                    ontouchstart="this.src='SD/png/Button_Ready_Yellow.png'"
                    onmouseup="this.src='SD/png/Button_Ready_Blue.png'"
                    ontouchend="this.src='SD/png/Button_Ready_Blue.png'"
                    onclick="teststreamurl()">
            </div>
        </div>
        <div style="display: flex;">
            <div style="flex: 0 0 calc(100% - 66px); height: 66px;">
                HomepageUrl
                <input type="text" class="boxstyle" style=" width: calc(100% - 8px);" id="homepageurl" placeholder="HomepageURL">
            </div>
            <div style="flex: 1; padding-left: 2px; height: 66px;">
                <img src="SD/png/Button_Ready_Blue.png" alt="Vol_up"
                    onmousedown="this.src='SD/png/Button_Ready_Yellow.png'"
                    ontouchstart="this.src='SD/png/Button_Ready_Yellow.png'"
                    onmouseup="this.src='SD/png/Button_Ready_Blue.png'"
                    ontouchend="this.src='SD/png/Button_Ready_Blue.png'"
                    onclick="window.open(homepageurl.value, '_blank')"/>
            </div>
        </div>
        <div style="display: flex;">
            <div style="flex: 0 0 calc(100% - 66px); height: 66px;">
                LogoUrl
                <input type="text" class="boxstyle" style="width: calc(100% - 8px);" onclick="refreshCanvas()"
                id="favicon" placeholder="Favicon">
            </div>
            <div style="flex: 1;  padding-left: 2px; height: 66px;">
                <img src="SD/png/Button_Ready_Blue.png" alt="Vol_up"
                    onmousedown="this.src='SD/png/Button_Ready_Yellow.png'"
                    ontouchstart="this.src='SD/png/Button_Ready_Yellow.png'"
                    onmouseup="this.src='SD/png/Button_Ready_Blue.png'"
                    ontouchend="this.src='SD/png/Button_Ready_Blue.png'"
                    onclick="window.open(favicon.value, '_blank')"/>
            </div>
        </div>
        <hr>
        <div style="display: flex;">
            <div style="flex: 0 0 156px; padding: 1px 5px 5px 1px;">
                <canvas id="canvas" width="144" height="144" class="playable-canvas"></canvas>
            </div>
            <div style="flex: 1;">
                <div style="flex: 1; height: 38px; padding-left: 10px;">
                    <input type="text" class="boxstyle" style="width: calc(100% - 74px);"
                                id="rb_stationname" placeholder="Change the Stationname here"
                                oninput="validateStationname()"
                                title="Here the station name can be changed. Since the station name is the same as the file name of the logo,
                                 invalid characters colour the content red.">
                </div>
                <div style="flex: 1; justify-content: flex-end; padding-top: 4px; padding-left: 10px;">
                    <img src="SD/png/Button_Upload_Blue.png" alt="Upload" title="UPLOAD TO SD FOLDER"
                        onmousedown="this.src='SD/png/Button_Upload_Yellow.png'"
                        ontouchstart="this.src='SD/png/Button_Upload_Yellow.png'"
                        onmouseup="this.src='SD/png/Button_Upload_Blue.png'"
                        ontouchend="this.src='SD/png/Button_Upload_Blue.png'"
                        onclick="uploadCanvasImage()"/>
                    <img src="SD/png/Button_Download_Blue.png" alt="Download" title="Download to PC"
                        onmousedown="this.src='SD/png/Button_Download_Yellow.png'"
                        ontouchstart="this.src='SD/png/Button_Download_Yellow.png'"
                        onmouseup="this.src='SD/png/Button_Download_Blue.png'"
                        ontouchend="this.src='SD/png/Button_Download_Blue.png'"
                        onclick="downloadCanvasImage()"/>
                    <img src="SD/png/Button_Previous_Blue.png" alt="addGrid" title="Add station to the end of the list"
                        onmousedown="this.src='SD/png/Button_Previous_Yellow.png'"
                        ontouchstart="this.src='SD/png/Button_Previous_Yellow.png'"
                        onmouseup="this.src='SD/png/Button_Previous_Blue.png'"
                        ontouchend="this.src='SD/png/Button_Previous_Blue.png'"
                        onclick="addStationsToGrid()"/>

                    <input class="boxstyle" style="width: 50px; text-align: center; margin-top: 15px;
                           vertical-align: top; margin-left: 10px;" type="text" id="CountryCode" placeholder="CC"
                           title="Country Code">
                </div>
            </div>
            <form method="post" accept-charset="utf-8" name="form1">
                <input name="hidden_data" id="hidden_data" type="hidden">
            </form>
        </div>
    </div>
<!--===============================================================================================================================================-->
<!--=====================================================  S E T T I N G S  =======================================================================-->
<!--===============================================================================================================================================-->
    <div id="tab-content6">
        <div class="settings-grid">

            <!-- General settings -->
            <section class="settings-card">
                <h3><span class="icon">⚙</span> General settings</h3>

                <div class="settings-stack">
                    <div class="settings-action-list">
                        <a class="settings-action" href="#" onclick="showTab8(); return false;">
                            <img src="SD/png/Remote_Control_Blue.png"
                                 alt="IR Settings"
                                 title="Remote Control Settings"
                                 onmousedown="this.src='SD/png/Remote_Control_Yellow.png'"
                                 ontouchstart="this.src='SD/png/Remote_Control_Yellow.png'"
                                 onmouseup="this.src='SD/png/Remote_Control_Blue.png'"
                                 ontouchend="this.src='SD/png/Remote_Control_Blue.png'">
                            <span>IR Settings</span>
                        </a>

                        <a class="settings-action" href="#" onclick="showTab9(); return false;">
                            <img src="SD/png/Button_BT_Blue.png"
                                 alt="KCX BT Emitter Settings"
                                 title="KCX BT Emitter Settings"
                                 onmousedown="this.src='SD/png/Button_BT_Yellow.png'"
                                 ontouchstart="this.src='SD/png/Button_BT_Yellow.png'"
                                 onmouseup="this.src='SD/png/Button_BT_Blue.png'"
                                 ontouchend="this.src='SD/png/Button_BT_Blue.png'">
                            <span>KCX BT Emitter Settings</span>
                        </a>
                    </div>

                    <hr class="settings-divider">

                    <div class="settings-row">
                        <label for="TimeZoneSelect"><strong>Timezone</strong></label>
                        <select id="TimeZoneSelect" class="settings-control"
                                onchange="setTimeZone(this)"></select>
                    </div>

                    <hr class="settings-divider">

                    <div class="settings-row">
                        <label for="chk_timeSpeech">Time announcement on the hour</label>
                        <input type="checkbox" id="chk_timeSpeech"
                               onclick="wsSend('set_timeAnnouncement=' + document.getElementById('chk_timeSpeech').checked);">
                        <select id="timeSpeechLang" name="timeSpeechLang"
                                onchange="wsSend('set_timeSpeechLang=' + this.value)">
                            <option value="fr">fr</option>
                            <option value="en">en</option>
                            <option value="ru">ru</option>
                        </select>
                    </div>
                </div>
            </section>

            <!-- Bluetooth settings -->
            <section class="settings-card">
                <h3><span class="icon">ᛒ</span> Bluetooth Audio</h3>

                <div class="settings-stack">
                    <div class="settings-row">
                        <label for="chk_bt">BT Power</label>
                        <input type="checkbox" id="chk_bt"
                               onclick="wsSend('set_bt_power=' + document.getElementById('chk_bt').checked);">
                    </div>

                    <div class="settings-row">
                        <label for="BTname">BT sink name</label>
                        <input id="BTname" type="text" inputmode="text"
                               class="settings-control"
                               onchange="this.value=this.value.replace(',', '.');">
                        <button id="btnBTnameOK" type="button" onclick="set_BTname();">OK</button>
                    </div>
                </div>
            </section>

            <!-- Display and alarm -->
            <section class="settings-card">
                <h3><span class="icon">▣</span> Display &amp; alarm</h3>

                <div class="settings-stack">
                    <div>
                        <div class="settings-subtitle"><strong>Sleep mode</strong></div>
                        <div class="settings-radio-list">
                            <label for="sleepMode0">
                                <input type="radio" id="sleepMode0" name="sleepMode"
                                       value="display off"
                                       onclick="wsSend('set_sleepMode=0');">
                                Display off
                            </label>
                            <label for="sleepMode1">
                                <input type="radio" id="sleepMode1" name="sleepMode"
                                       value="show the time" checked
                                       onclick="wsSend('set_sleepMode=1');">
                                Show the time
                            </label>
                        <label for="sleepMode2">
                                <input type="radio" id="sleepMode2" name="sleepMode"
                                       value="weather clock"
                                       onclick="wsSend('set_sleepMode=2');">
                                Weather clock
                            </label>
                        </div>
                    </div>

                    <div class="settings-row">
                        <label for="selScreensaver"><strong>Screensaver timeout</strong></label>
                        <select id="selScreensaver"
                                onchange="wsSend('set_screensaver=' + this.value);">
                            <option value="0">Off</option>
                            <option value="1">1 min</option>
                            <option value="3">3 min</option>
                            <option value="5">5 min</option>
                            <option value="10">10 min</option>
                            <option value="15">15 min</option>
                            <option value="30">30 min</option>
                        </select>
                    </div>

                    <div style="margin-top:10px; display:flex; align-items:center; gap:10px;">
                        <label for="rng_saverOpacity" style="min-width:170px;">Screensaver Opacity:</label>
                            <input type="range" id="rng_saverOpacity" min="20" max="100" step="5" value="55"
                                oninput="document.getElementById('lbl_saverOpacity').innerText = this.value + '%';"
                                onchange="wsSend('set_saverOpacity=' + this.value);"
                                style="width:180px; accent-color:#38bdf8;">
                            <span id="lbl_saverOpacity" style="min-width:44px; font-weight:bold; color:#38bdf8;">55%</span>
                    </div>

                    <hr class="settings-divider">

                    <div>
                        <div class="settings-subtitle"><strong>Alarm</strong></div>
                        <div class="settings-stack">
                            <div class="settings-row">
                                <label for="selRingVolume">Ring Volume</label>
                                <select id="selRingVolume" class="settings-short-select"
                                        onchange="wsSend('set_ringVolume=' + this.value);"
                                        title="This is the volume at which the ringtone sounds in the event of an alarm. A value of 0 skips the ringtone sequence and immediately turns on the radio.">
                                </select>
                                <span class="txtRingVolume settings-inline-value" id="txtRingVolume"></span>
                            </div>

                            <div class="settings-row">
                                <label for="selVolumeAfterAlarm">Radio Volume After Alarm</label>
                                <select id="selVolumeAfterAlarm" class="settings-short-select"
                                        onchange="wsSend('set_volAfterAlarm=' + this.value);"
                                        title="This is the volume at which the radio plays. This volume is maintained as long as it is not manually changed.">
                                </select>
                                <span class="txtVolumeAfterAlarm settings-inline-value" id="txtVolumeAfterAlarm"></span>
                            </div>
                        </div>
                    </div>
                </div>
            </section>

            <!-- Audio settings -->
            <section class="settings-card">
                <h3><span class="icon">♫</span> Audio</h3>

                <div class="settings-row">
                    <label for="selVolumeSteps">Volume steps</label>
                    <select id="selVolumeSteps" class="settings-short-select"
                            onchange="wsSend('set_volumeSteps=' + this.value);"
                            title="Specifies the number of volume levels to choose from. 21 is the lowest value. A change adjusts all other volume values to the new default.">
                    </select>
                    <span class="settings-inline-value">Current: <span class="txtVolumeSteps" id="txtVolumeSteps"></span></span>
                </div>
            </section>

            <!-- Radio Browser Auto-Sync -->
            <section class="settings-card settings-card-wide">
                <h3><span class="icon">⟳</span> Radio Browser Auto-Sync</h3>
                <div class="settings-stack">
                    <div class="settings-row">
                        <label><strong>Manual Sync</strong></label>
                        <button type="button" class="button_sync" onclick="triggerStationSync()">Sync Stations Now</button>
                        <span id="sync_status_tab6" class="sync-status-badge">Idle</span>
                    </div>
                    <div id="sync_info_tab6" style="display:flex; flex-wrap:wrap; gap:6px 18px; padding:10px 12px; background:#0f172a; border:1px solid #334155; border-radius:8px; font-size:13.5px; color:#cbd5e1;">
                        Loading sync stats...
                    </div>
                    <div style="font-size: 13px; color: #94a3b8;">
                        Automatically syncs country lists configured in <code>/Stations/sync_config.txt</code> during Table Clock mode (Soft Power) or between 00:00&ndash;06:00 when idle.
                    </div>
                </div>
            </section>

            <!-- Weather settings -->
            <section class="settings-card settings-card-wide"> 
                <h3><span class="icon">☀</span> Weather</h3>

                <div class="settings-weather-grid">
                    <div class="settings-stack">
                        <div class="settings-row">
                            <label for="CitySelect">City</label>
                            <select id="CitySelect" class="settings-control"
                                    onchange="selectCity(this)"></select>
                        </div>

                        <div class="settings-row">
                            <label for="CityLong">Longitude</label>
                            <input id="CityLong" type="text" inputmode="decimal"
                                   onchange="this.value=this.value.replace(',', '.');">
                        </div>

                        <div class="settings-row">
                            <label for="CityLat">Latitude</label>
                            <input id="CityLat" type="text" inputmode="decimal"
                                   onchange="this.value=this.value.replace(',', '.');">
                        </div>

                        <div class="settings-row">
                            <label></label>
                            <button id="btnCityOK" type="button" onclick="setOwnLocation();">Apply location</button>
                        </div>
                    </div>

                    <div class="settings-weather-units">
                        <div class="settings-row">
                            <label for="selTempUnit">Unit of temperature</label>
                            <select id="selTempUnit"
                                    onchange="wsSend('set_temperature_unit=' + this.value);">
                                <option value="C">°C</option>
                                <option value="F">°F</option>
                            </select>
                        </div>

                        <div class="settings-row">
                            <label for="selPressUnit">Unit of pressure</label>
                            <select id="selPressUnit"
                                    onchange="wsSend('set_pressure_unit=' + this.value);">
                                <option value="hPa">hPa</option>
                                <option value="mmHg">mmHg</option>
                            </select>
                        </div>

                        <div class="settings-row">
                            <label for="selWindUnit">Unit of wind speed</label>
                            <select id="selWindUnit"
                                    onchange="wsSend('set_wind_speed_unit=' + this.value);">
                                <option value="km/h">km/h</option>
                                <option value="m/s">m/s</option>
                                <option value="bft">bft</option>
                            </select>
                        </div>
                    </div>
                </div>
            </section>

        </div>
    </div>
<!--===============================================================================================================================================-->
 <div id="tab-content7">  <!-- Info / About -->
        <div class="about-card">
            <h2>WebRadio OS v6.7 &mdash; ESP32-P4 Internet Radio</h2>
            <p style="margin: 4px 0;">
                Standalone native Radio UI touch Internet Radio, SD/DLNA Media Player &amp; Weather Clock receiver customized for the Waveshare ESP32-P4 platform.
                <br><strong>Version:</strong> <span style="color: #4ade80; font-weight: 700;">v6.7 (19 Dec 2026)</span>
                &nbsp;&bull;&nbsp; <strong>Author:</strong> <strong style="color: #fbbf24;">Vijay Hibbare</strong>
                &nbsp;&bull;&nbsp; <strong>Email:</strong> <a href="mailto:vijay_hibbare@yahoo.co.in">vijay_hibbare@yahoo.co.in</a>
            </p>
            <div class="about-specs">
                <div><strong>MCU:</strong> ESP32-P4 Dual-Core 360 MHz + 32 MB PSRAM</div>
                <div><strong>Display:</strong> 4.3&quot; MIPI-DSI ST7701 (800&times;480) + GT911 Touch</div>
                <div><strong>GUI Engine:</strong> Native Radio UI (100% Legacy-Free)</div>
                <div><strong>Audio:</strong> ES8311 DAC, 3-Band EQ &amp; WAV Recorder (audioI2S)</div>
                <div><strong>Storage:</strong> SDMMC 4-bit (<code>/Stations/</code>, <code>/Media/</code>, <code>/settings.json</code>, <code>/favourites.json</code>)</div>
                <div><strong>Weather &amp; Sync:</strong> NTP + Open-Meteo Screensaver &amp; <a target="_blank" rel="noopener noreferrer" href="https://api.radio-browser.info/">Radio Browser API</a></div>
            </div>
        </div>
        <div id="controls">
          <label>
            <input type="checkbox" id="toggleTerminal" onchange="toggleTerminalChanged(this)">
            Show Terminal
          </label>
        </div>
        <div id="imageContainer">
            <table>
                <tr>
                    <label for="label-infopic" onclick="wsSend('hardcopy')">
                        <img id="label-infopic" src="SD/common/WebRadioUI.jpg" alt="img">
                    </label>
                </tr>
            </table>
        </div>
        <div id="terminal" style="display: none;"></div>
    </div>
<!--===============================================================================================================================================-->
    <div id="tab-content8">   <!-- IR Settings -->
        <div id="notification2" class="notification1"></div>
        <div>
        <table id="ir_table">
            <tr>
            <th> A </th>
            <th> <input type="text" class="boxstyle_s" id="ir_command_A"> </th>
            <th style="width:180px; text-align: left;"> IR address </th>
            <th> C </th>
            <th> <input type="text" class="boxstyle_s" id="ir_command_C"> </th>
            <th style="width:180px; text-align: left;"> IR command </th>
            <th></th>
            <th></th>
            <th style="width:180px; text-align: left;"></th>
            <th></th>
            <th></th>
            <th style="width:180px; text-align: left;"></th>
            <th></th>
            </tr>

            <tr>
            <td> 0 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_0" onclick="IRclick(0)"  onkeyup="chIRcmd(0)" onchange="IRupdateJSON(0)"></td>
            <td class="table_cell1"> ZERO </td>
            <td> 10 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_10" onclick="IRclick(10)" onkeyup="chIRcmd(10)" onchange="IRupdateJSON(10)"></td>
            <td class="table_cell2"> MUTE </td>
            <td> 20 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_20" onclick="IRclick(20)" onkeyup="chIRcmd(20)" onchange="IRupdateJSON(20)"></td>
            <td class="table_cell2"> ON/OFF </td>
            <td> 30 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_30" onclick="IRclick(30)" onkeyup="chIRcmd(30)" onchange="IRupdateJSON(30)"></td>
            <td class="table_cell2"> CH+ </td>
            </tr>

            <tr>
            <td> 1 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_1" onclick="IRclick(1)" onkeyup="chIRcmd(1)" onchange="IRupdateJSON(1)"></td>
            <td class="table_cell1"> ONE</td>
            <td> 11 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_11" onclick="IRclick(11)" onkeyup="chIRcmd(11)" onchange="IRupdateJSON(11)"></td>
            <td class="table_cell2"> ARROW RIGHT </td>
            <td> 21 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_21" onclick="IRclick(21)" onkeyup="chIRcmd(21)" onchange="IRupdateJSON(21)"></td>
            <td class="table_cell2"> RADIO </td>
            <td> 31 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_31" onclick="IRclick(31)" onkeyup="chIRcmd(31)" onchange="IRupdateJSON(31)"></td>
            <td class="table_cell2"> CH- </td>
            </tr>

            <tr>
            <td> 2 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_2" onclick="IRclick(2)" onkeyup="chIRcmd(2)" onchange="IRupdateJSON(2)"></td>
            <td class="table_cell1">  TWO </td>
            <td> 12 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_12" onclick="IRclick(12)" onkeyup="chIRcmd(12)" onchange="IRupdateJSON(12)"></td>
            <td class="table_cell2"> ARROW LEFT </td>
            <td> 22 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_22" onclick="IRclick(22)" onkeyup="chIRcmd(22)" onchange="IRupdateJSON(22)"></td>
            <td class="table_cell2"> PLAYER </td>
            <td> 32 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_32" onclick="IRclick(32)" onkeyup="chIRcmd(32)" onchange="IRupdateJSON(32)"></td>
            <td class="table_cell2"> - </td>
            </tr>

            <tr>
            <td> 3 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_3" onclick="IRclick(3)" onkeyup="chIRcmd(3)" onchange="IRupdateJSON(3)"></td>
            <td class="table_cell1">  THREE </td>
            <td> 13 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_13" onclick="IRclick(13)" onkeyup="chIRcmd(13)" onchange="IRupdateJSON(13)"></td>
            <td class="table_cell2"> ARROW DOWN </td>
            <td> 23 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_23" onclick="IRclick(23)" onkeyup="chIRcmd(23)" onchange="IRupdateJSON(23)"></td>
            <td class="table_cell2"> DLNA </td>
            <td></td>
            <td></td>
            <td></td>
            </tr>

            <tr>
            <td> 4 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_4" onclick="IRclick(4)" onkeyup="chIRcmd(4)" onchange="IRupdateJSON(4)"></td>
            <td class="table_cell1"> FOUR </td>
            <td> 14 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_14" onclick="IRclick(14)" onkeyup="chIRcmd(14)" onchange="IRupdateJSON(14)"></td>
            <td class="table_cell2"> ARROW UP </td>
            <td> 24 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_24" onclick="IRclick(24)" onkeyup="chIRcmd(24)" onchange="IRupdateJSON(24)"></td>
            <td class="table_cell2"> CLOCK </td>
            <td></td>
            <td></td>
            <td></td>
            </tr>

            <tr>
            <td> 5 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_5" onclick="IRclick(5)" onkeyup="chIRcmd(5)" onchange="IRupdateJSON(5)"></td>
            <td class="table_cell1"> FIVE </td>
            <td> 15 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_15" onclick="IRclick(15)" onkeyup="chIRcmd(15)" onchange="IRupdateJSON(15)"></td>
            <td class="table_cell2"> MODE </td>
            <td> 25 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_25" onclick="IRclick(25)" onkeyup="chIRcmd(25)" onchange="IRupdateJSON(25)"></td>
            <td class="table_cell2"> OFF TIMER </td>
            <td></td>
            <td></td>
            <td></td>
            </tr>

            <tr>
            <td> 6 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_6" onclick="IRclick(6)" onkeyup="chIRcmd(6)" onchange="IRupdateJSON(6)"></td>
            <td class="table_cell1"> SIX </td>
            <td> 16 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_16" onclick="IRclick(16)" onkeyup="chIRcmd(16)" onchange="IRupdateJSON(16)"></td>
            <td class="table_cell2"> OK </td>
            <td> 26 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_26" onclick="IRclick(26)" onkeyup="chIRcmd(26)" onchange="IRupdateJSON(26)"></td>
            <td class="table_cell2"> VOLUME+ </td>
            <td></td>
            <td></td>
            <td></td>
            </tr>

            <tr>
            <td> 7 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_7" onclick="IRclick(7)" onkeyup="chIRcmd(7)" onchange="IRupdateJSON(7)"></td>
            <td class="table_cell1"> SEVEN </td>
            <td> 17 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_17" onclick="IRclick(17)" onkeyup="chIRcmd(17)" onchange="IRupdateJSON(17)"></td>
            <td class="table_cell2"> - </td>
            <td> 27 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_27" onclick="IRclick(27)" onkeyup="chIRcmd(27)" onchange="IRupdateJSON(27)"></td>
            <td class="table_cell2"> VOLUME- </td>
            <td></td>
            <td></td>
            <td></td>
            </tr>

            <tr>
            <td> 8 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_8" onclick="IRclick(8)" onkeyup="chIRcmd(8)" onchange="IRupdateJSON(8)"></td>
            <td class="table_cell1"> EIGHT </td>
            <td> 18 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_18" onclick="IRclick(18)" onkeyup="chIRcmd(18)" onchange="IRupdateJSON(18)"></td>
            <td class="table_cell2"> PAUSE/RESUME </td>
            <td> 28 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_28" onclick="IRclick(28)" onkeyup="chIRcmd(28)" onchange="IRupdateJSON(28)"></td>
            <td class="table_cell2"> << 30s </td>
            <td></td>
            <td></td>
            <td></td>
            </tr>

            <tr>
            <td> 9 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_9" onclick="IRclick(9)" onkeyup="chIRcmd(9)" onchange="IRupdateJSON(9)"></td>
            <td class="table_cell1"> NINE </td>
            <td> 19 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_19" onclick="IRclick(19)" onkeyup="chIRcmd(19)" onchange="IRupdateJSON(19)"></td>
            <td class="table_cell2"> STOP </td>
            <td> 29 </td>
            <td> <input type="text" class="boxstyle_s" id="ir_command_29" onclick="IRclick(29)" onkeyup="chIRcmd(29)" onchange="IRupdateJSON(29)"></td>
            <td class="table_cell2"> >> 30s </td>
            <td></td>
            <td></td>
            <td></td>
            </tr>
        </table>
        <br>

        <div style="display: flex; justify-content: center; gap: 10px; margin: 0 auto; width: 100%;">
            &nbsp;
            <button class="button_120x30 buttonblue" onclick="saveIRbuttons_json()" title="make a backup">save</button>
            &nbsp;
            <button class="button_120x30 buttonblue"
                    onclick="javascript:document.getElementById('file2').click();"
                    title="load your own ir buttons">load
            </button>
        </div>
        <input id="file2" type="file" accept="application/json" style="visibility: hidden;
                    width: 0px;" onchange="loadIRbuttons_json(this.files);">

        <p>Here you can assign a function to the buttons on your NEC remote control. Press a button on your remote
           control and then click on the text field for the desired function. You can test the function immediately.
           Once all the keys you want are assigned, save the settings. This process only needs to be done once.</p>
        </div>
    </div>
<!--===============================================================================================================================================-->
    <div id="tab-content9"> <!-- KCX BT Emitter Settings -->
        <div style="display:flex">
            <div id="div-BT-logo" style="flex: 0 0 150px;">
                <img id="label-bt-logo" onclick="wsSend('KCX_BT_connected')">
                <label for="label-logo" id="label-bt-mode"> unknown </label>
            </div>
            <div style="flex: 1 0; position: relative;  padding-top: 20px;">
            <div style="height: 223px; overflow-x: hidden; overflow-y: auto; width: 640px;" >
                <table>
                    <thead>
                    <tr>
                    <th style="height: 0;"></th>
                    <th style="height: 0;"><div style="position: absolute; top: 0; margin-left: 25px;"> saved BT MAC address </div></th>
                    <th style="height: 0;"></th>
                    <th style="height: 0;"><div style="position: absolute; top: 0; margin-left: 25px;"> saved BT Name </div></th>
                    </tr>
                    </thead>

                    <tbody>
                    <tr>
                    <td class="table_cell1"> 0 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_addr" readonly></td>
                    <td class="table_cell1"> 0 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_name" readonly></td>
                    </tr>

                    <tr>
                    <td class="table_cell1"> 1 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_addr" readonly></td>
                    <td class="table_cell1"> 1 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_name" readonly></td>
                    </tr>

                    <tr>
                    <td class="table_cell1"> 2 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_addr" readonly></td>
                    <td class="table_cell1"> 2 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_name" readonly></td>
                    </tr>

                    <tr>
                    <td class="table_cell1"> 3 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_addr" readonly></td>
                    <td class="table_cell1"> 3 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_name" readonly></td>
                    </tr>

                    <tr>
                    <td class="table_cell1"> 4 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_addr" readonly></td>
                    <td class="table_cell1"> 4 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_name" readonly></td>
                    </tr>

                    <tr>
                    <td class="table_cell1"> 5 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_addr" readonly></td>
                    <td class="table_cell1"> 5 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_name" readonly></td>
                    </tr>

                    <tr>
                    <td class="table_cell1"> 6 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_addr" readonly></td>
                    <td class="table_cell1"> 6 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_name" readonly></td>
                    </tr>

                    <tr>
                    <td class="table_cell1"> 7 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_addr" readonly></td>
                    <td class="table_cell1"> 7 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_name" readonly></td>
                    </tr>

                    <tr>
                    <td class="table_cell1"> 8 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_addr" readonly></td>
                    <td class="table_cell1"> 8 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_name" readonly></td>
                    </tr>

                    <tr>
                    <td class="table_cell1"> 9 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_addr" readonly></td>
                    <td class="table_cell1"> 9 </td>
                    <td> <input type="text" class="boxstyle_m" name="bt_name" readonly></td>
                    </tr>
                    </tbody>
                </table>
            </div>
            </div>
        </div>
        <br>
        <div style="display:flex">
            <div style="flex: 0 0 150px;">
                <button class="button_120x30 buttonblue"
                   onclick="wsSend('KCX_BT_changeMode')"
                   onmousedown="this.style.backgroundColor='#D62C1A'"
                   ontouchstart="this.style.backgroundColor='#D62C1A'"
                   onmouseup="this.style.backgroundColor='blue'"
                   ontouchend="this.style.backgroundColor='blue'"
                   id="BT Mode" title="receive <---> transmit">BT Mode
                </button>
            </div>
            <div style="flex: 1 0; padding-left: 20px;">
                &nbsp;
                <button class="button_120x30 buttonred"
                    onclick="clear_BT_memItems()"
                    onmousedown="this.style.backgroundColor='black'"
                    ontouchstart="this.style.backgroundColor='black'"
                    onmouseup="this.style.backgroundColor='red'"
                    ontouchend="this.style.backgroundColor='red'"
                    id="loadSD" title="cleat all saved items">Clear
                </button>
            </div>
        </div>
        <br>
        <div style="display:flex">
            <div style="flex: 0 0 150px;">
                <table>
                    <thead>
                    <tr>
                    <th style=""> scanned BT MAC address</th>
                    <th style=""></th>
                    <th style=""> scanned BT Name </th>
                    <th style=""></th>
                    </tr>
                    </thead>

                    <tbody>
                    <tr>
                    <td> <input type="text" class="boxstyle_200x36" name="bt_scan_addr"> </td>
                    <td class="table_cell1"> <button class="button_20x36 buttongreen"  onclick="addScannedAddr(0)"
                                                                                       onmousedown="this.style.backgroundColor='#D62C1A'"
                                                                                       ontouchstart="this.style.backgroundColor='#D62C1A'"
                                                                                       onmouseup="this.style.backgroundColor='#128F76'"
                                                                                       ontouchend="this.style.backgroundColor='#128F76'"
                                                                                       id="addName1" title="add BT Name to the table">+
                                                                                       </button></td>
                    <td> <input type="text" class="boxstyle_200x36" name="bt_scan_name"> </td>
                    <td class="table_cell1"> <button class="button_20x36 buttongreen"  onclick="addScannedName(0)"
                                                                                       onmousedown="this.style.backgroundColor='#D62C1A'"
                                                                                       ontouchstart="this.style.backgroundColor='#D62C1A'"
                                                                                       onmouseup="this.style.backgroundColor='#128F76'"
                                                                                       ontouchend="this.style.backgroundColor='#128F76'"
                                                                                       id="addName2" title="add BT Name to the table">+
                                                                                       </button></td>
                    </tr>
                    <tr>
                    <td> <input type="text" class="boxstyle_200x36" name="bt_scan_addr"> </td>
                    <td class="table_cell1"> <button class="button_20x36 buttongreen"  onclick="addScannedAddr(1)"
                                                                                       onmousedown="this.style.backgroundColor='#D62C1A'"
                                                                                       ontouchstart="this.style.backgroundColor='#D62C1A'"
                                                                                       onmouseup="this.style.backgroundColor='#128F76'"
                                                                                       ontouchend="this.style.backgroundColor='#128F76'"
                                                                                       id="addName3" title="add BT Name to the table">+
                                                                                       </button></td>
                    <td> <input type="text" class="boxstyle_200x36" name="bt_scan_name"> </td>
                    <td class="table_cell1"> <button class="button_20x36 buttongreen"  onclick="addScannedName(1)"
                                                                                       onmousedown="this.style.backgroundColor='#D62C1A'"
                                                                                       ontouchstart="this.style.backgroundColor='#D62C1A'"
                                                                                       onmouseup="this.style.backgroundColor='#128F76'"
                                                                                       ontouchend="this.style.backgroundColor='#128F76'"
                                                                                       id="addName4" title="add BT Name to the table">+
                                                                                       </button></td>
                    </tr>
                    <tr>
                    <td> <input type="text" class="boxstyle_200x36" name="bt_scan_addr"> </td>
                    <td class="table_cell1"> <button class="button_20x36 buttongreen"  onclick="addScannedAddr(2)"
                                                                                       onmousedown="this.style.backgroundColor='#D62C1A'"
                                                                                       ontouchstart="this.style.backgroundColor='#D62C1A'"
                                                                                       onmouseup="this.style.backgroundColor='#128F76'"
                                                                                       ontouchend="this.style.backgroundColor='#128F76'"
                                                                                       id="addName5" title="add BT Name to the table">+
                                                                                       </button></td>
                    <td> <input type="text" class="boxstyle_200x36" name="bt_scan_name"> </td>
                    <td class="table_cell1"> <button class="button_20x36 buttongreen"  onclick="addScannedName(2)"
                                                                                       onmousedown="this.style.backgroundColor='#D62C1A'"
                                                                                       ontouchstart="this.style.backgroundColor='#D62C1A'"
                                                                                       onmouseup="this.style.backgroundColor='#128F76'"
                                                                                       ontouchend="this.style.backgroundColor='#128F76'"
                                                                                       id="addName6" title="add BT Name to the table">+
                                                                                       </button></td>
                    </tr>
                    </tbody>
                </table>
            </div>
            <div style="flex: 1 0; padding-left: 20px;">
                <img src="SD/png/Button_Volume_Down_Blue.png" alt="BT_Vol_down"
                    onmousedown="this.src='SD/png/Button_Volume_Down_Yellow.png'"
                    ontouchstart="this.src='SD/png/Button_Volume_Down_Yellow.png'"
                    onmouseup="this.src='SD/png/Button_Volume_Down_Blue.png'"
                    ontouchend="this.src='SD/png/Button_Volume_Down_Blue.png'"
                    onclick="wsSend('KCX_BT_downvolume')">
                <img src="SD/png/Button_Volume_Up_Blue.png" alt="BT_Vol_up"
                    onmousedown="this.src='SD/png/Button_Volume_Up_Yellow.png'"
                    ontouchstart="this.src='SD/png/Button_Volume_Up_Yellow.png'"
                    onmouseup="this.src='SD/png/Button_Volume_Up_Blue.png'"
                    ontouchend="this.src='SD/png/Button_Volume_Up_Blue.png'"
                    onclick="wsSend('KCX_BT_upvolume')">
                <img src="SD/png/Button_Pause_Blue.png" alt="BT_Pause"
                    onmousedown="this.src='SD/png/Button_Pause_Yellow.png'"
                    ontouchstart="this.src='SD/png/Button_Pause_Yellow.png'"
                    onmouseup="this.src='SD/png/Button_Pause_Blue.png'"
                    ontouchend="this.src='SD/png/Button_Pause_Blue.png'"
                    onclick="wsSend('KCX_BT_pause')">
                <img id="BT_Power" src="SD/png/BT_Blue.png" alt="BT_Pause"
                    onmousedown="this.src='SD/png/BT_Yellow.png'"
                    ontouchstart="this.src='SD/png/BT_Yellow.png'"
                    onclick="wsSend('KCX_BT_power')"
                    title="switch Bluetooth on/off">
            </div>
        </div>
    </div>
<!--===============================================================================================================================================-->

</div>

<script src="index.js?v=652"></script>

</body>
</html>

)=====";

#endif /* INDEX_H_ */
