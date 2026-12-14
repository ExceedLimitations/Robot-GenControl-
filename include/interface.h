#pragma once
#include <Arduino.h>

const char ROBOT_UI[] PROGMEM = R"ROBOT_UI_PAGE(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#f4f7fc">
  <title>Robot Studio · Humanoid Motion Controller</title>
  <style>
    :root {
      color-scheme: light;
      --ink: #16243d;
      --muted: #586984;
      --line: #dfe5ef;
      --paper: #f4f7fc;
      --accent: #2859dd;
      --tint: #edf3ff;
      --shadow: 0 2px 4px #1c365006, 0 5px 18px #1e426204;
    }
    * { box-sizing: border-box }
    html { scroll-padding-top: 112px }
    body { margin: 0; background: var(--paper); color: var(--ink); font: 15px/1.5 "Segoe UI",system-ui,sans-serif; -webkit-font-smoothing: antialiased }
    button, input, select { font: inherit }
    button,summary { cursor: pointer; touch-action: manipulation }
    button:disabled { opacity: .6; cursor: default }
    :focus-visible { outline: 3px solid #699aff; outline-offset: 3px }
    [hidden] { display: none !important }
    h1,h2,h3,h4,p { margin: 0 }
    h1 { font-size: clamp(25px,2.5vw,32px); letter-spacing: -.04em; line-height: 1.2; font-weight: 700 }
    #viewTitle:focus { outline: none }
    h2,h3 { font-size: 19px; letter-spacing: -.03em; line-height: 1.3; font-weight: 650 }
    h3,.brand,.nav,.nav button,.right-controls,.connection,.btn,.card-actions,.mode-settings summary,.section-heading,.panel-header,.joint-head { display: flex; align-items: center; gap: 9px }
    .sprite,.sr-only { position: absolute; width: 1px; height: 1px; overflow: hidden; clip-path: inset(50%); white-space: nowrap }
    .icon { width: 20px; height: 20px; flex: none; fill: none; stroke: currentColor; stroke-width: 1.85; stroke-linecap: round; stroke-linejoin: round }
    h3 .icon { color: var(--accent); width: 22px; height: 22px }
    .masthead { background: white; border-bottom: 1px solid var(--line) }
    .masthead-inner,.main { width: min(100% - 64px,1184px); margin: 0 auto }
    .masthead-inner,.topbar,.section-heading,.panel-header,.joint-head { justify-content: space-between }
    .masthead-inner { display: flex; align-items: center; gap: 20px; min-height: 72px }
    .brand { font-size: 21px; letter-spacing: -.045em; white-space: nowrap }
    .brand-icon { display: grid; place-items: center; width: 38px; height: 38px; color: white; background: linear-gradient(140deg,#548aff,#2351d5); border-radius: 11px; box-shadow: 0 3px 7px #345ada21 }
    .brand-icon .icon { width: 26px; height: 26px }
    .nav { align-self: stretch; gap: clamp(8px,2vw,32px) }
    .nav button { position: relative; height: 100%; justify-content: center; padding: 4px; border: 0; background: transparent; color: var(--muted); font-size: 14px; font-weight: 600; white-space: nowrap }
    .nav button:hover,.nav button.active { color: var(--accent) }
    .nav button.active::after { content: ""; position: absolute; inset: auto 0 -1px; height: 3px; background: currentColor; border-radius: 3px 3px 0 0 }
    .nav .icon { width: 18px; height: 18px }
    .topbar { position: sticky; top: 0; z-index: 5; display: flex; align-items: center; gap: 12px; padding: 24px 0; background: var(--paper) }
    .right-controls { gap: 20px; min-width: 0 }
    .connection { padding: 6px 12px; border-radius: 30px; font-size: 12px; font-weight: 600; color: #925008; background: #fff6e5; border: 1px solid #f6dfb6; white-space: nowrap }
    .connection i { width: 7px; height: 7px; border-radius: 50%; background: #df8915 }
    .connection.online { color: #11694e; background: #ebfbf4; border-color: #b6ead5 }
    .connection.online i { background: #19a978 }
    #stateValue { font-size: 14px; font-weight: 600; color: var(--muted); display: flex; align-items: center; gap: 8px; line-height: 1.25 }
    #stateValue::before { content: ""; width: 8px; height: 8px; flex: none; border-radius: 50%; background: #8190aa; box-shadow: 0 0 0 4px #8190aa20 }
    #stateValue.ready::before { background: #0caa76; box-shadow: 0 0 0 4px #0caa7620 }
    .btn { display: inline-flex; justify-content: center; border: 1px solid #d3ddea; border-radius: 9px; background: white; color: var(--ink); padding: 10px 16px; min-height: 42px; line-height: 1.35; font-size: 14px; font-weight: 600; transition: background .16s,border-color .16s,box-shadow .16s,transform .16s }
    .btn:hover:enabled { background: #f2f6ff; border-color: #b6c9ef }
    .btn:active:enabled { transform: translateY(1px) }
    .btn .icon { width: 17px; height: 17px }
    .btn-small { font-size: 13px; padding: 7px 11px; min-height: 35px; gap: 6px }
    .btn-primary,#irLearn { background: var(--accent); border-color: transparent; color: white }
    .btn-primary:hover:enabled,#irLearn:hover:enabled { background: #1947c2 }
    .btn-danger { color: #ba2639; background: #fff5f6; border-color: #f2d5d9 }
    .btn-danger:hover:enabled { background: #ffe7ea; border-color: #ebacb5 }
    #stopTop { color: white; background: #d93242; border-color: #ca283b; box-shadow: 0 2px 4px #bc1b3024; white-space: nowrap }
    #stopTop::before { content: ""; width: 11px; height: 11px; background: white; border-radius: 2px }
    #stopTop:hover { background: #bd2033 }
    .control-layout,.library-layout { display: grid; gap: 20px }
    .control-layout { grid-template-columns: minmax(382px,1fr) minmax(0,1.68fr); align-items: start }
    .panel,.library-section,.hero { min-width: 0; padding: 22px; border-radius: 17px; box-shadow: var(--shadow) }
    .panel,.library-section { background: white; border: 1px solid var(--line) }
    .hero { position: relative; isolation: isolate; overflow: hidden; color: white; padding: 25px; background: radial-gradient(ellipse at 86% 42%,#2652a6,transparent 54%),linear-gradient(115deg,#101e39,#1a3468); min-height: 100%; display: flex; flex-direction: column; align-items: start; justify-content: center }
    .hero::before { content: ""; position: absolute; inset: 0; z-index: -2; background-image: linear-gradient(#bbdcff14 1px,transparent 1px),linear-gradient(90deg,#bbdcff14 1px,transparent 1px); background-size: 22px 22px; mask-image: linear-gradient(90deg,transparent 10%,black) }
    .hero-bot { position: absolute; bottom: 0; right: -3%; width: 52%; z-index: -1 }
    .hero h2 { display: flex; gap: 9px; align-items: center; font-size: 22px }
    .hero h2 .icon { color: #8fb8ff; width: 24px; height: 24px }
    .hero p,.hero small { max-width: 55%; color: #d4e2fa; font-size: 13px; line-height: 1.5 }
    .hero p { margin: 9px 0 18px }
    .hero small { display: flex; align-items: flex-start; gap: 6px; margin-top: 14px; font-size: 12px }
    .hero small .icon { color: #ffd08a; width: 15px; height: 15px; margin-top: 2px }
    .hero-actions { width: min(55%,198px); display: grid; gap: 9px }
    .hero-actions .btn { padding: 10px 6px; font-size: 13px }
    .hero .btn-primary { background: #396fff; box-shadow: inset 0 1px #ffffff30,0 3px 9px #0a153c29 }
    .hero .btn-primary:disabled { opacity: 1; background: #244771; color: #d0e6ff; box-shadow: none }
    .hero .btn-primary:enabled:hover { background: #285bec }
    .hero .btn-ghost { background: #10234980; border-color: #99afd180; color: white }
    .hero .btn-ghost:hover { background: #304b78 }
    .robot-actions { position: relative }
    .robot-actions h3 { min-height: 30px }
    .mode-settings summary { position: absolute; top: 19px; right: 22px; padding: 7px 11px; line-height: 18px; font-size: 13px; font-weight: 600; color: var(--muted); background: #f7f9fd; border: 1px solid var(--line); border-radius: 8px; gap: 6px; list-style: none }
    .mode-settings summary::-webkit-details-marker { display: none }
    .mode-settings .icon { width: 16px; height: 16px }
    .mode-settings[open] summary,.mode-settings summary:hover { background: var(--tint); color: var(--accent) }
    .mode-settings[open] summary .icon:last-child { transform: rotate(180deg) }
    .mode-fields { display: flex; flex-wrap: wrap; gap: 12px; margin-top: 16px; padding-top: 12px; border-top: 1px solid var(--line) }
    .mode-buttons { display: grid; grid-template-columns: repeat(2,minmax(0,1fr)); gap: 10px; margin-top: 17px }
    .mode-buttons .btn { display: grid; min-width: 0; grid-template-columns: auto 1fr auto; gap: 2px 12px; padding: 11px 14px; text-align: left; color: var(--ink); background: #fff; border: 1px solid #d8e0ee; border-radius: 11px }
    .mode-buttons .btn:disabled { opacity: 1; background: #f9fbfe; border-color: #e3e9f3; color: #354561 }
    .mode-buttons .btn::after { content: ""; border-block: 5px solid transparent; border-left: 8px solid var(--accent); grid-column: 3; grid-row: 1 / span 2 }
    .mode-buttons .btn:disabled::after { border-left-color: #aebbd0 }
    .mode-buttons .btn .figure { width: 38px; height: 38px; padding: 7px; color: var(--accent); border-radius: 10px; background: #e8efff; grid-row: span 2 }
    .mode-buttons small { font-size: 12px; font-weight: 400; color: var(--muted); grid-column: 2 }
    .mode-buttons .btn:hover:enabled,.mode-buttons .btn.playing { border-color: #7199fb; background: #f5f8ff; box-shadow: 0 3px 10px #2859dd16 }
    .mode-buttons .btn.playing { box-shadow: inset 0 0 0 1px var(--accent); color: var(--accent) }
    .mode-buttons .btn.playing::after { width: 11px; height: 11px; border: 0; border-radius: 50%; background: var(--accent); box-shadow: 0 0 0 4px #2859dd22 }
    .gestures { margin-top: 20px }
    .gesture-top { display: flex; justify-content: space-between; align-items: center; gap: 5px; flex-wrap: wrap }
    #gestureHint { display: flex; gap: 6px; align-items: center; font-size: 12px; color: var(--muted) }
    #gestureHint .icon { width: 14px; height: 14px }
    .gestures .mode-buttons { grid-template-columns: repeat(7,minmax(0,1fr)); gap: 12px }
    .gestures .btn { position: relative; display: flex; align-items: center; flex-direction: column; gap: 3px; padding: 0 0 11px; overflow: hidden; justify-content: start; text-align: center; font-size: 14px }
    .gestures .btn:disabled { background: white }
    .gestures .btn::after { position: absolute; right: 12px; top: 12px; border-width: 4px 0 4px 7px }
    .gestures .btn:disabled::after { display: none }
    .drawing { width: 100%; height: 99px; padding: 6px 0; margin-bottom: 7px; background: var(--wash); color: var(--tone) }
    [data-mode="7"] { --tone:#3778eb; --wash:#eaf2ff }
    [data-mode="8"] { --tone:#159e8d; --wash:#e1f6f2 }
    [data-mode="9"] { --tone:#845aea; --wash:#f1ebff }
    [data-mode="10"] { --tone:#e4861d; --wash:#fff2dc }
    [data-mode="11"] { --tone:#e7645a; --wash:#ffedeb }
    [data-mode="12"] { --tone:#1695cf; --wash:#e2f4ff }
    [data-mode="13"] { --tone:#df5085; --wash:#ffebf4 }
    .duration { font-size: 12px; font-weight: 500; color: var(--muted); font-variant-numeric: tabular-nums }
    .library-layout { grid-template-columns: 1fr 1fr; align-items: start; margin: 20px 0 }
    .library-section { padding-bottom: 5px }
    .section-heading { padding-bottom: 15px; border-bottom: 1px solid var(--line) }
    .section-heading .btn,#addStep { color: var(--accent); background: var(--tint); border-color: transparent }
    .section-heading .btn:hover,#addStep:hover { background: #dfeaff }
    .count { display: inline-grid; place-items: center; min-width: 24px; height: 23px; padding: 0 6px; font: 600 12px "Segoe UI",sans-serif; letter-spacing: 0; background: #edf1f8; color: var(--muted); border-radius: 7px }
    .motion-card { display: grid; grid-template-columns: minmax(0,1fr) auto; align-items: center; gap: 3px 12px; padding: 16px 0; border-bottom: 1px solid var(--line) }
    .motion-card:last-child { border-bottom: 0 }
    .motion-card h4 { font-size: 15px; font-weight: 600; overflow-wrap: anywhere }
    .motion-card p { grid-column: 1; overflow-wrap: anywhere }
    .motion-card p,.footer-note,.hardware { color: var(--muted); font-size: 13px }
    .card-actions { grid-column: 2; grid-row: 1 / span 2; gap: 6px }
    .card-actions .btn { padding: 7px 11px; font-size: 13px }
    .card-actions .icon { width: 14px; height: 14px; color: var(--accent) }
    .empty { color: var(--muted); padding: 20px 0 }
    .page-heading { margin-bottom: 16px; color: var(--muted) }
    .note { padding: 12px 16px; border: 1px solid #f3dda5; border-radius: 10px; color: #775116; background: #fff8e7; font-size: 14px; margin-bottom: 18px }
    #tab-remote .library-section { margin-top: 18px }
    #irLast, #irEvent, #irNotice { overflow-wrap: anywhere }
    #irNotice.error { color: #a22c30 }
    #irPrompt, #irCancel { margin-block: 12px }
    .panel-header { flex-wrap: wrap; margin-bottom: 12px }
    .sliders { display: grid; grid-template-columns: repeat(4,minmax(0,1fr)); gap: 14px; margin: 16px 0 22px }
    .channel-group { min-width: 0; margin: 0; padding: 8px 14px 4px; background: var(--paper); border: 1px solid var(--line); border-radius: 8px }
    .channel-group legend { padding: 0 4px; font-size: 13px; color: var(--muted); font-weight: 600 }
    .joint { padding: 10px 0 }
    .joint + .joint { border-top: 1px solid var(--line) }
    .timeline { background: var(--tint); padding: 14px 16px; border-radius: 8px; margin: 16px 0 }
    .timeline-head { display: flex; justify-content: space-between; flex-wrap: wrap; gap: 6px; font-size: 13px }
    .timeline-head strong { font-variant-numeric: tabular-nums }
    .timeline-track { display: flex; height: 12px; gap: 2px; margin-top: 10px }
    .timeline-step { display: flex; min-width: 0; border-radius: 3px; overflow: hidden }
    .move-segment { background: var(--accent) }
    .wait-segment { background: repeating-linear-gradient(135deg,#92afe8 0 3px,#cedfff 3px 6px) }
    .timing-key { color: var(--muted); display: inline-flex; align-items: center; gap: 6px }
    .timing-key i { width: 12px; height: 8px; border-radius: 2px }
    .routine-path { grid-column: 1 / -1; display: flex; flex-wrap: wrap; gap: 4px 16px; list-style-position: inside; padding: 0; margin: 8px 0 0; color: var(--muted); font-size: 13px }
    .routine-path li { overflow-wrap: anywhere }
    
    .step-row { padding: 14px 0; border-top: 1px solid var(--line) }
    .joint-head { font-size: 13px; font-weight: 600 }
    .channel-id { display: block; font-size: 11px; font-weight: 500; color: var(--muted); font-variant-numeric: tabular-nums }
    .joint-head output { color: var(--accent); font-variant-numeric: tabular-nums }
    input[type=range] { width: 100%; margin: 8px 0 0; accent-color: var(--accent) }
    .joint-range { display: flex; justify-content: space-between; font-size: 11px; color: var(--muted) }
    .form-line { display: flex; align-items: end; flex-wrap: wrap; gap: 10px; padding-top: 16px; border-top: 1px solid var(--line) }
    .field { display: grid; gap: 5px; flex: 1 1 180px }
    .field label, .step-row label { display: block; font-size: 13px; font-weight: 600 }
    .field input, .field select, .step-row input, .step-row select { display: block; width: 100%; min-width: 0; padding: 10px 12px; color: var(--ink); background: white; border: 1px solid #c6d1e3; border-radius: 8px }
    .step-row { display: grid; grid-template-columns: 28px minmax(0,2fr) repeat(2,minmax(0,1fr)) 38px; gap: 12px; align-items: center }
    .step-num { display: grid; place-items: center; width: 28px; height: 28px; background: var(--tint); color: var(--accent); border-radius: 50%; font-weight: 600; font-variant-numeric: tabular-nums }
    .step-row label { margin-bottom: 4px }
    .step-remove { padding: 6px }
    .footer-note { margin-top: 16px }
    footer { border-top: 1px solid var(--line); margin: 32px 0; padding-top: 14px }
    footer .footer-note { margin: 0 0 8px }
    .hardware summary { cursor: pointer; width: fit-content }
    .hardware p { margin: 6px 0 }
    .toast { position: fixed; bottom: 16px; right: 16px; z-index: 10; max-width: min(90vw,420px); padding: 12px 16px; background: var(--ink); color: white; border-radius: 8px; font-size: 14px }
    .toast.error { background: #842c30 }
    #tab-remote .library-section { padding-bottom: 16px }
    #irList:empty::before { content: "Connect to the ESP32 to view saved buttons."; display: block; color: var(--muted); margin: 12px 0 4px }
    .remote-guide { display: flex; align-items: center; gap: 22px; margin-top: 20px; padding: 18px; background: var(--paper); border-radius: 12px }
    .remote-guide svg { flex: none; width: 65px }
    .remote-guide h4 { font-weight: 600 }
    .remote-guide ol { padding-left: 18px; color: var(--muted); font-size: 14px; margin: 7px 0 0 }
    .remote-guide li + li { margin-top: 4px }
    .remote-guide li::marker { color: var(--accent); font-weight: 600 }
    #irEvent:not(:empty),#irNotice:not(:empty),#irLast:not(:empty) { margin: 12px 0 0; padding: 10px 14px; border-radius: 9px }
    #irEvent:not(:empty) { background: var(--tint); color: #2048a2 }
    #irLast:not(:empty) { font: 13px/1.5 Consolas,monospace; background: #16243d; color: #d9ebff }
    #irNotice:not(:empty) { background: #e9f9f3; color: #0f654c }
    #irNotice.error:not(:empty) { background: #fff0f1; color: #a72636 }
    #irPrompt { color: var(--muted); font-size: 14px }
    #irList .motion-card h4 { font-family: Consolas,monospace }
    .joint-head output { background: var(--tint); padding: 3px 8px; border-radius: 6px; font-size: 14px }
    .field,.step-row > div { min-width: 0 }
    .field input:focus,.field select:focus,.step-row input:focus,.step-row select:focus { border-color: var(--accent) }
    .timeline { padding: 18px }
    .timeline-track { height: 16px }
    .step-row { align-items: end }
    .step-num { border-radius: 8px; margin-bottom: 7px }
    .step-remove { font-size: 20px; height: 42px }
    @media (max-width: 1120px) {
      .masthead-inner,.main { width: calc(100% - 40px) }
      .gestures .mode-buttons { gap: 8px }
      .gestures .btn { font-size: 13px }
      .drawing { height: 90px }
      .robot-actions .btn { padding: 11px 10px; column-gap: 8px }
      .control-layout { grid-template-columns: minmax(361px,1fr) 1.55fr }
      .hero { padding: 21px }
      .nav { gap: 12px }
    }
    @media (max-width: 960px) {
      .masthead-inner { flex-wrap: wrap; gap: 6px; padding-top: 14px }
      .nav { order: 3; width: 100%; justify-content: space-between; height: 54px }
      .control-layout,.library-layout { grid-template-columns: 1fr }
      .hero { min-height: 190px; padding: 22px 26px }
      .hero-bot { width: 180px; right: 5%; bottom: -20px }
      .hero-actions { width: min(66%,400px); grid-template-columns: 1fr 1fr }
      .hero p,.hero small { max-width: 66% }
      .hero small { margin-top: 10px }
      .gestures .mode-buttons { display: flex; flex-wrap: wrap; gap: 12px }
      .gestures .btn { flex: 1 1 21%; font-size: 14px }
      .sliders { grid-template-columns: repeat(2,minmax(0,1fr)) }
    }
    @media (max-width: 640px) {
      .masthead-inner,.main { width: calc(100% - 28px) }
      .brand { font-size: 18px }
      .brand-icon { width: 33px; height: 33px }
      .nav { height: 65px; gap: 2px }
      .nav button { flex: 1; padding: 0; gap: 5px; font-size: 11px; flex-direction: column; letter-spacing: -.025em }
      .topbar { padding: 15px 0; gap: 8px }
      h1 { font-size: 23px }
      h3 { font-size: 17px; gap: 6px }
      h3 .icon { width: 19px; height: 19px }
      .right-controls { gap: 7px }
      #stateValue { font-size: 11px; margin-left: 5px; max-width: 90px }
      #stopTop { padding: 9px 12px; font-size: 13px }
      .control-layout,.library-layout { gap: 14px }
      .gestures { margin-top: 14px }
      #gestureHint { font-size: 11px }
      .library-layout { margin-top: 14px }
      .panel,.library-section { padding: 16px; border-radius: 14px }
      .library-section { padding-bottom: 2px }
      .hero { padding: 20px; min-height: 0 }
      .hero h2 { font-size: 19px }
      .hero p { max-width: 61%; font-size: 12px; margin-bottom: 14px }
      .hero small { max-width: 60%; line-height: 1.35 }
      .hero-bot { width: min(53%,218px); right: -6%; bottom: 0 }
      .hero-actions { width: min(59%,190px); grid-template-columns: 1fr }
      .mode-settings summary { top: 15px; right: 16px; padding: 5px 8px }
      .mode-buttons { gap: 8px; margin-top: 12px }
      .robot-actions .btn { padding: 11px 9px; grid-template-columns: auto 1fr; gap: 5px 8px; font-size: 13px }
      .robot-actions .btn .figure { width: 30px; height: 30px; padding: 4px; grid-row: 1 }
      .robot-actions small { grid-column: 1/-1; font-size: 11px }
      .robot-actions .btn::after { display: none }
      .gestures .mode-buttons { gap: 8px }
      .gestures .btn { flex-basis: 30%; font-size: 12px }
      .gestures .greeting { flex-basis: 100%; flex-direction: row; align-items: center; padding: 0; gap: 12px }
      .gestures .greeting .duration { margin-left: auto; margin-right: 20px }
      .drawing { height: 78px; padding: 6px 0 }
      .greeting .drawing { width: 33%; height: 62px; margin: 0 }
      .remote-guide { padding: 14px; gap: 12px }
      .remote-guide svg { width: 46px }
      .remote-guide ol { font-size: 13px }
      .field { flex-basis: 100% }
      .field input,.field select,.step-row input,.step-row select { font-size: 16px }
      .step-row { grid-template-columns: 1fr 1fr }
      .step-pose { grid-column: 1/-1 }
      .step-remove { grid-column: 2; grid-row: 1; justify-self: end; width: 42px }
      .step-num { margin: 0; align-self: center }
      .btn-small { min-height: 40px }
      .card-actions .btn { padding: 7px 9px }
    }
    @media (max-width: 510px) {
      .topbar { display: grid; grid-template-columns: 1fr auto; gap: 6px; padding: 11px 0 13px }
      .right-controls { display: contents }
      #stateValue { grid-row: 2; max-width: none; font-size: 12px }
      #stopTop { grid-row: 1/3; grid-column: 2 }
      .sliders { grid-template-columns: 1fr }
      .motion-card { grid-template-columns: 1fr }
      .card-actions { grid-column: auto; grid-row: auto; margin-top: 8px }
      .motion-card .card-actions .btn { flex: 1 }
      .toast { inset: auto 14px 14px; max-width: none }
    }
    @media (max-width: 385px) {
      .nav button { font-size: 10px }
      h1 { font-size: 20px }
      .hero { padding: 16px }
      .hero-bot { width: 54%; right: -7% }
      .hero-actions .btn { font-size: 12px; gap: 4px }
      .robot-actions .btn { padding: 8px 6px; column-gap: 4px }
      .gestures .btn { flex-basis: 43% }
      .gestures .greeting { flex-basis: 100% }
      .mode-settings summary .icon:last-child { display: none }
      .robot-actions h3 .icon { display: none }
    }
    @media (prefers-reduced-motion: reduce) { .btn { transition: none } }
  </style>
</head>
<body>
  <svg class="sprite" xmlns="http://www.w3.org/2000/svg" aria-hidden="true">
    <defs>
      <g id="bot"><path d="M12 6V3m-1 0h2M2 11v5m20-5v5"/><rect x="4.5" y="6" width="15" height="14" rx="4"/><path d="M9 12v2m6-2v2M10 17h4"/></g>
      <g id="grid"><rect x="3" y="3" width="7" height="7" rx="1.4"/><rect x="14" y="3" width="7" height="7" rx="1.4"/><rect x="3" y="14" width="7" height="7" rx="1.4"/><rect x="14" y="14" width="7" height="7" rx="1.4"/></g>
      <g id="adjust"><path d="M3 7h4m4 0h10M3 17h10m4 0h4"/><circle cx="9" cy="7" r="2.3"/><circle cx="15" cy="17" r="2.3"/></g>
      <g id="sequence"><path d="M5 6h12a3 3 0 0 1 0 6H7a3 3 0 0 0 0 6h12m-3-3 3 3-3 3"/><circle cx="5" cy="6" r="2" fill="currentColor"/></g>
      <g id="remote"><rect x="7" y="9" width="10" height="13" rx="3"/><path d="M5.5 4.5a10 10 0 0 1 13 0M9 7a5.5 5.5 0 0 1 6 0M10.5 13h3m-3 3h.1m2.9 0h.1m-3.1 3h.1m2.9 0h.1"/></g>
      <path id="power" d="M12 2v10M6 5a9 9 0 1 0 12 0"/>
      <path id="warn" d="M10.3 4a2 2 0 0 1 3.4 0l8.4 14.1a2 2 0 0 1-1.7 3H3.6a2 2 0 0 1-1.7-3ZM12 9v5m0 3.3v.1"/>
      <path id="signal" d="M2 12h4l3-9 6 18 3-9h4"/>
      <path id="spark" d="M10 4c1 6 2.5 8 8 9-5.5 1-7 3-8 9-1-6-2.5-8-8-9 5.5-1 7-3 8-9Zm9-2v6m-3-3h6"/>
      <g id="poses"><circle cx="12" cy="4" r="2"/><path d="M3 7l9 2 9-2M12 9v5m-5 7 5-7 5 7"/></g>
      <g id="bolt"><path d="M14 2 4 14h7l-1 8 10-12h-7Z"/></g>
      <path id="timer" d="M9 2h6m3 5 2-2m-8 8 3-4m5 4a8 8 0 1 1-16 0 8 8 0 1 1 16 0Z"/>
      <path id="plus" d="M5 12h14m-7-7v14"/>
      <path id="play" d="M6 4.5a1.4 1.4 0 0 1 2-1.2l12 7.5a1.4 1.4 0 0 1 0 2.4L8 20.7a1.4 1.4 0 0 1-2-1.2Z" fill="currentColor" stroke="none"/>
      <g id="lock"><rect x="5" y="10" width="14" height="11" rx="2"/><path d="M8 10V7a4 4 0 0 1 8 0v3m-4 5v2"/></g>
      <path id="down" d="m6 9 6 6 6-6"/>
      <g id="m1"><circle cx="12" cy="4" r="2.1"/><path d="M9.5 20.5 10 14V9m4.5 11.5L14 14V9M7 14V9q0-1 1-1h8q1 0 1 1v5M8 21h2m4 0h2"/></g>
      <g id="m2"><circle cx="14" cy="4" r="2"/><path d="m5 13 3-4 5-1-2 6-2 4-5 2m7-6 5 2 1 5m-4-13 2 4 4 1"/></g>
      <g id="m3"><circle cx="14" cy="4" r="2"/><path d="m4 21 5-3 2-4 2-6-4 1-3 4m7-5 3 3 4-2m-9 5 5 1 4 5"/></g>
      <g id="m4"><use href="#m2"/><path d="M1 6h6m-6 3h3m-3 7h3"/></g>
      <g id="m5"><circle cx="11" cy="5" r="2.2"/><path d="m18 21-3-1 1-6-8 1 3-6h9M8 15l4 2-2 4h3M4 5v6m-2-2 2 2 2-2"/></g>
      <g id="m6"><path d="M4 9a8.5 8.5 0 0 1 14-4l2 2m0-5v5h-5m5 8a8.5 8.5 0 0 1-14 4l-2-2m0 5v-5h5"/><path d="m13 11-2 3h4l-1 3m-1-6h4"/><circle cx="13" cy="8" r="1"/></g>
      <linearGradient id="shell" x2=".75" y2="1"><stop stop-color="white"/><stop offset=".46" stop-color="#f3f7ff"/><stop offset=".76" stop-color="#b9c9e2"/><stop offset="1" stop-color="#7188ae"/></linearGradient>
      <linearGradient id="visor" x2=".2" y2="1"><stop stop-color="#314566"/><stop offset=".6" stop-color="#09162d"/><stop offset="1" stop-color="#142544"/></linearGradient>
      <linearGradient id="trim" x2="1" y2=".4"><stop stop-color="#73beff"/><stop offset=".5" stop-color="#426ff4"/><stop offset="1" stop-color="#1e40ad"/></linearGradient>
      <g id="mini-head" stroke="#24365a" stroke-width="1.7">
        <rect x="-21" y="-5" width="42" height="12" rx="4" fill="currentColor"/>
        <rect x="-17" y="-13" width="34" height="27" rx="10" fill="url(#shell)"/>
        <rect x="-14.5" y="-8" width="29" height="17" rx="7" fill="url(#visor)" stroke-width="1.2"/>
        <path d="M-6-2v5M6-2v5" stroke="#7deaff" stroke-width="3.4" stroke-linecap="round"/>
      </g>
      <g id="mini-body" stroke="#24365a" stroke-width="1.7">
        <rect x="-10" y="7" width="20" height="29" rx="5" fill="#344465"/>
        <path d="M-13 16Q-13 11-8 11H8Q13 11 13 16L10 28Q9 31 6 31H-6Q-9 31-10 28Z" fill="url(#shell)"/>
        <rect x="-6" y="18" width="12" height="6" rx="3" fill="currentColor" stroke-width="1"/>
      </g>
      <g id="mini-boot" stroke="#24365a" stroke-width="1.7"><path d="M-6-6H5L7 1Q7 4 4 4H-7Q-9 4-9 1Z" fill="url(#shell)"/><path d="M-7 1H5" stroke="currentColor" stroke-width="2"/></g>
      <g id="hand"><circle r="5.7" stroke="#24365a" stroke-width="1.8" fill="currentColor"/><path d="M-3 0a3 3 0 0 1 3-3" fill="none" stroke="white" opacity=".7" stroke-linecap="round"/></g>
    </defs>
  </svg>
  <header class="masthead">
    <div class="masthead-inner">
      <div class="brand"><span class="brand-icon" aria-hidden="true"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#bot"/></svg></span><strong>Robot Studio</strong></div>
      <nav class="nav" aria-label="Main navigation">
        <button class="active" aria-current="page" type="button" data-tab="library"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#grid"/></svg>Motion Library</button>
        <button type="button" data-tab="editor"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#adjust"/></svg>Pose Editor</button>
        <button type="button" data-tab="builder"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#sequence"/></svg>Routine Builder</button>
        <button type="button" data-tab="remote"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#remote"/></svg>IR Remote</button>
      </nav>
      <span class="connection" id="connection"><i></i><span id="connectionText">Connecting...</span></span>
    </div>
  </header>
    <main class="main">
      <header class="topbar"><div><h1 id="viewTitle" tabindex="-1">Motion Library</h1></div><div class="right-controls"><strong id="stateValue" role="status">Connecting...</strong><button type="button" class="btn btn-danger" id="stopTop">Stop Motion</button></div></header>

      <section class="tab-section" id="tab-library">
        <div class="control-layout">
        <section class="hero" aria-labelledby="stateHeading">
          <svg class="hero-bot" viewBox="0 0 230 280" aria-hidden="true">
            <g stroke="#6399ff" fill="none">
              <circle cx="122" cy="133" r="103" opacity=".32"/><circle cx="122" cy="133" r="94" opacity=".54" stroke-dasharray="1 7" stroke-width="3"/>
              <path d="M18 66h12m-6-6v12M192 25h10m-5-5v10M4 181h10m-5-5v10M210 175h14m-7-7v14" stroke-width="1.5"/>
            </g>
            <g stroke="#101f3c" stroke-width="2.5" stroke-linejoin="round">
              <path d="M70 176Q23 174 19 221L4 280H189L178 203 136 175Z" fill="#243d68"/>
              <path d="M59 182Q28 173 15 209L10 233 42 243Z" fill="url(#shell)"/>
              <path d="M28 198Q18 204 16 222L22 223 31 201Z" fill="url(#trim)" stroke="none"/>
              <path d="M13 250L2 278H30L37 253Z" fill="url(#shell)"/>
              <path d="M42 230L64 265H123L166 204 142 171 67 168Z" fill="#647da8"/>
              <path d="M58 165L81 158 130 160 166 180 160 224 125 253 72 258 42 236 35 206Q33 184 58 165Z" fill="url(#shell)"/>
              <path d="M38 203Q42 177 62 173L77 171Q96 193 136 177L149 185 113 203 55 207Z" fill="white" opacity=".85" stroke="none"/>
              <path d="M43 220L65 242 102 240 132 214 122 240 105 254 72 257 44 235Z" fill="#8fa4c6" stroke="none"/>
              <path d="M53 209L66 228 101 226 117 205Z" fill="#17294b"/>
              <path d="M65 214L70 220 97 219 103 212Z" fill="url(#trim)" stroke="#5386ef" stroke-width="1"/>
              <path d="M75 216l18-1" stroke="#85f4ff" stroke-width="3" stroke-linecap="round"/>
              <path d="M47 268L73 277 123 272 139 254M49 258L73 267 119 262" fill="none" stroke="#6a81a8" stroke-width="5"/>
              <ellipse cx="102" cy="166" rx="40" ry="14" fill="#839abd"/>
              <path d="M78 133V165Q108 183 132 162V134Z" fill="url(#visor)"/>
              <path d="M80 154Q106 169 130 151M82 163Q105 176 129 160" stroke="#506784" fill="none" stroke-width="3"/>
              <g transform="rotate(-6 110 100)">
                <path d="M55 82L40 83Q32 84 32 96V118Q32 125 42 125H51Z" fill="url(#trim)"/>
                <path d="M42 94Q45 48 102 46L135 48Q178 52 181 95L177 119Q173 151 128 156L81 154Q40 148 42 94Z" fill="url(#shell)"/>
                <path d="M55 72Q73 42 139 54L151 61Q88 51 55 80Z" fill="white" stroke="none"/>
                <path d="M71 76Q48 76 46 95L48 118Q52 140 75 141L116 140Q143 138 148 114L150 94Q149 77 129 75Z" fill="url(#visor)" stroke="#7186aa" stroke-width="4"/>
                <path d="M51 108Q48 83 69 82L125 81Q91 84 51 108Z" fill="#829cc5" stroke="none" opacity=".29"/>
                <path d="M73 99V114M117 99V114" stroke="#1079f8" opacity=".55" stroke-width="17" stroke-linecap="round"/>
                <path d="M73 99V114M117 99V114" stroke="#73f4ff" stroke-width="9" stroke-linecap="round"/>
                <path d="M73 100v5m44-5v5" stroke="#c9fcff" stroke-width="4" stroke-linecap="round"/>
                <path d="M151 90L145 72 138 69 136 56M150 121L147 136 136 146" stroke="#7c90b0" stroke-width="1.4" fill="none"/>
                <rect x="157" y="81" width="34" height="51" rx="16" fill="#203456"/>
                <rect x="161" y="82" width="30" height="47" rx="14" fill="url(#trim)" stroke="#c2dcff"/>
                <path d="M179 94V116" stroke="#162e6d" stroke-width="9" stroke-linecap="round"/>
                <path d="M180 98V112" stroke="#73ecff" stroke-linecap="round"/>
              </g>
              <path d="M151 191Q137 224 142 252L149 280H211L205 224Z" fill="url(#visor)"/>
              <path d="M139 199Q162 153 197 188Q213 208 211 242L197 251 151 240 135 223Z" fill="url(#shell)"/>
              <path d="M154 186Q173 167 193 191L204 212 178 209Z" fill="white" stroke="none"/>
              <path d="M178 193L192 200 201 228 188 229Z" fill="url(#trim)" stroke="#748eb9" stroke-width="1"/>
              <path d="M149 258Q180 263 209 271L212 281H142Z" fill="url(#shell)"/>
            </g>
          </svg>
          <h2 id="stateHeading"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#signal"/></svg>Servo signals</h2><p>Support the robot off the ground before enabling servo signals.</p>
          <div class="hero-actions"><button class="btn btn-primary" type="button" id="enableBtn"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#power"/></svg><span id="enableText">Enable servo signals</span></button><button class="btn btn-ghost" type="button" id="relaxBtn">Disable signals</button></div>
          <small><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#warn"/></svg>Disabling signals can cause the robot to fall.</small>
        </section>
        <section class="panel robot-actions" aria-labelledby="actionHeading">
          <h3 id="actionHeading"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#bolt"/></svg>Robot actions</h3>
          <div class="mode-buttons">
            <button type="button" class="btn" disabled data-mode="1"><span>Stand</span><small>Hold calibrated pose</small></button>
            <button type="button" class="btn" disabled data-mode="2"><span>Lunge 1</span><small>Hold first lunge</small></button>
            <button type="button" class="btn" disabled data-mode="3"><span>Lunge 2</span><small>Hold second lunge</small></button>
            <button type="button" class="btn" disabled data-mode="4"><span>Walk 5 s</span><small>Return to standing</small></button>
            <button type="button" class="btn" disabled data-mode="5"><span>Squat once</span><small>Raise arms, then stand</small></button>
            <button type="button" class="btn" disabled data-mode="6"><span>Squat loop</span><small>Repeat until stopped</small></button>
          </div>
          <details class="mode-settings"><summary aria-label="Stand, lunge and walk timing"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#adjust"/></svg>Timing<svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#down"/></svg></summary>
            <div class="mode-fields">
              <div class="field"><label for="snapMs">Pose transition (ms)</label><input id="snapMs" type="number" min="100" max="1500" value="300" required></div>
              <div class="field"><label for="walkMs">Walk step (ms)</label><input id="walkMs" type="number" min="150" max="2000" value="400" required></div>
            </div>
          </details>
        </section>
        </div>
        <section class="panel gestures" aria-labelledby="gestureHeading">
          <div class="gesture-top"><h3 id="gestureHeading"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#spark"/></svg>Gestures and dance</h3><span id="gestureHint"><svg class="icon" aria-hidden="true" viewBox="0 0 24 24"><use href="#lock"/></svg>Enable signals to play</span></div>
          <div class="mode-buttons">
            <button type="button" class="btn" disabled data-mode="7" data-ms="4000"><span>Clap</span><small>Clap five times</small></button>
            <button type="button" class="btn" disabled data-mode="8" data-ms="2990"><span>Wave</span><small>Wave four times</small></button>
            <button type="button" class="btn" disabled data-mode="9" data-ms="9040"><span>Folk dance</span><small>Six poses, two cycles</small></button>
            <button type="button" class="btn" disabled data-mode="10" data-ms="4770"><span>Flag signals</span><small>Semaphore A–G</small></button>
            <button type="button" class="btn" disabled data-mode="11" data-ms="3180"><span>Dab</span><small>Hold for two seconds</small></button>
            <button type="button" class="btn" disabled data-mode="12" data-ms="8700"><span>Lupang Hinirang</span><small>Conduct, then salute</small></button>
            <button type="button" class="btn greeting" disabled data-mode="13" data-ms="9255"><span>FSL greeting</span><small>Mabuhay! Ako si BB, Mahal Kita!</small></button>
          </div>
        </section>
        <div class="library-layout">
          <section class="library-section">
            <div class="section-heading"><h3><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#sequence"/></svg>Routines <span class="count" id="routineCount">&mdash;</span></h3><button class="btn btn-small" type="button" data-go="builder"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#plus"/></svg>New routine</button></div>
            <div class="card-grid" id="routineGrid"></div>
          </section>
          <section class="library-section">
            <div class="section-heading"><h3><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#poses"/></svg>Poses <span class="count" id="poseCount">&mdash;</span></h3><button class="btn btn-small" type="button" data-go="editor"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#plus"/></svg>New pose</button></div>
            <div class="card-grid" id="poseGrid"></div>
          </section>
        </div>
      </section>

      <section class="tab-section" id="tab-editor" hidden>
        <div class="page-heading"><p>Set the commanded angles, then save the pose or test it on the robot.</p></div>
        <div class="note">Before testing, support the robot off the ground and verify channel mapping, servo directions, and joint limits.</div>
        <div class="panel"><div class="panel-header"><h3><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#adjust"/></svg>Joint angles</h3><button class="btn btn-small" type="button" id="resetEditor">Load standing pose</button></div><div class="sliders" id="sliders"></div><div class="form-line"><div class="field"><label for="poseName">Pose name</label><input id="poseName" placeholder="e.g. Arm Raised" maxlength="23" autocomplete="off"></div><button class="btn btn-primary" type="button" id="savePose">Save pose</button><button class="btn" type="button" id="testPose">Test pose (move robot)</button></div></div>
      </section>

      <section class="tab-section" id="tab-builder" hidden>
        <div class="page-heading"><p>Arrange the poses in order and set the move and wait times for each step.</p></div>
        <div class="panel"><div class="panel-header"><h3><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#sequence"/></svg>Sequence steps</h3><button class="btn btn-small" type="button" id="addStep"><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#plus"/></svg>Add step</button></div><div id="timeline" class="timeline" hidden>
          <div class="timeline-head"><strong id="timingTotal"></strong><span class="timing-key"><i class="move-segment"></i>Move <i class="wait-segment"></i>Wait</span></div>
          <div class="timeline-track" id="timingTrack" aria-hidden="true"></div>
        </div><div class="builder" id="stepList"></div><div class="form-line"><div class="field"><label for="routineName">Routine name</label><input id="routineName" maxlength="23" placeholder="e.g. Greeting" autocomplete="off"></div><button class="btn btn-primary" type="button" id="saveRoutine">Save routine</button></div><p class="footer-note">Movement duration: 300–6000 ms per step · Hold time: 0–4000 ms · Maximum 10 steps per routine</p></div>
      </section>
      <section class="tab-section" id="tab-remote" hidden>
        <div class="panel">
          <div class="panel-header"><h3><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#remote"/></svg>Receiver</h3><button type="button" class="btn" id="irLearn" disabled>Learn button</button></div>
          <p id="irReceiver">Connect to the ESP32 to learn buttons.</p>
          <p id="irEvent" role="status"></p>
          <p id="irLast" class="footer-note"></p>
          <p id="irNotice" role="status"></p>
          <p id="irPrompt" role="status">Assign an easy-to-reach Stop button first.</p>
          <div class="form-line" id="irEditor" hidden>
            <div class="field"><label for="irAction">Button action</label><select id="irAction"></select></div>
            <button type="button" class="btn btn-primary" id="irSave">Save assignment</button>
          </div>
          <button type="button" class="btn btn-small" id="irCancel" hidden>Cancel</button>
          <div class="remote-guide" id="irGuide" hidden>
            <svg viewBox="0 0 76 136" aria-hidden="true">
              <path d="M23 10Q38-1 53 10M29 16Q38 10 47 16" stroke="#4272ee" stroke-width="3" fill="none" stroke-linecap="round"/>
              <rect x="11" y="23" width="54" height="110" rx="14" fill="url(#visor)"/>
              <rect x="20" y="33" width="13" height="10" rx="5" fill="#ff6670"/>
              <path d="M46 38h9" stroke="#acbedb" stroke-width="4" stroke-linecap="round"/>
              <circle cx="38" cy="67" r="17" fill="#465b81"/><circle cx="38" cy="67" r="10" fill="url(#trim)"/>
              <path d="M35 62v10l8-5Z" fill="white"/>
              <path d="M23 94h30M23 106h30M23 118h30" stroke="#cad5ec" stroke-width="6" stroke-linecap="round" stroke-dasharray="2 12"/>
            </svg>
            <div><h4>Set up your first buttons</h4>
              <ol><li>Open IR Remote on the ESP32 dashboard.</li><li>Choose Learn button, tap a key and save it as Stop.</li><li>Learn a second key and assign a gesture, pose or routine.</li></ol>
            </div>
          </div>
        </div>
        <section class="library-section"><h3><svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#grid"/></svg>Button assignments</h3><div id="irList"></div></section>
      </section>
      <footer>
        <p class="footer-note">Stop Motion holds the last commanded angles during playback. Only a physical disconnect cuts actuator power.</p>
        <details class="hardware"><summary>Hardware details</summary><p>ESP32 &middot; PCA9685 (0x40) &middot; 16 channels<br>Wi-Fi: <code>Humanoid-Control</code></p></details>
      </footer>
    </main>
  <div class="toast" id="toast" role="status" aria-live="polite" hidden></div>
  <script>
  (()=>{
    'use strict';
    const preview = location.protocol === 'file:' || new URLSearchParams(location.search).has('preview');
    const standing = [75,120,85,65,75,0,60,75,75,30,70,75,95,180,90,90];
    const mock = {armed:false, arming:false, state:'Outputs off',poses:[{id:0,name:'Standing',angles:standing},{id:1,name:'Demo: Raised Arm',angles:standing.map((x,i)=>i===0?85:x)},{id:2,name:'Demo: Arm Down',angles:standing.map((x,i)=>i===0?65:x)}],routines:[{id:0,name:'Demo: Greeting',steps:[{pose:1,duration:1200,hold:350},{pose:2,duration:900,hold:350},{pose:0,duration:1100,hold:0}]}]};
    let poses=[],routines=[],builderSteps=[],editorAngles=[...standing],lastStatus={},toastTimer;
    let jointMin=Array(16).fill(0),jointMax=Array(16).fill(180);
    const $=id=>document.getElementById(id);
    const pause=ms=>new Promise(r=>setTimeout(r,ms));
    function showToast(message,isError=false){const e=$('toast');e.textContent=message;e.className=isError?'toast error':'toast';e.hidden=false;clearTimeout(toastTimer);toastTimer=setTimeout(()=>e.hidden=true,4200)}
    function friendlyError(err){showToast((err&&err.message)||'Request failed',true)}
    async function api(method,path,data={}){
      if(preview){await pause(90);return mockApi(method,path,data)}
      const config={method,cache:'no-store'};
      if(method!=='GET'){config.headers={'Content-Type':'application/x-www-form-urlencoded'};config.body=new URLSearchParams(data).toString()}
      const res=await fetch(path,config);
      let obj={};try{obj=await res.json()}catch{}
      if(!res.ok||obj.ok===false)throw Error(obj.error||'Robot returned error '+res.status);
      return obj;
    }
    let demoTimer;
    function mockApi(method,path,data){
      if(path==='/api/config')return {min:Array(16).fill(0),max:Array(16).fill(180)};
      if(path==='/api/poses')return {poses:mock.poses};
      if(path==='/api/routines')return {routines:mock.routines};
      if(path==='/api/status'){
        const playing=mock.armed&&mock.state!=='Ready';
        return {...mock,poseCount:mock.poses.length,routineCount:mock.routines.length,playing,mode:playing?mock.mode:0};
      }
      if(path==='/api/mode'){
        if(!mock.armed)throw Error('Enable servo signals first');
        clearTimeout(demoTimer);
        const mode=Number(data.mode);
        mock.mode=mode;
        if(mode>6){
          const button=document.querySelector(`.gestures [data-mode="${mode}"]`);
          if(!button)throw Error('Unknown robot action');
          mock.state=button.querySelector('span').textContent;
          demoTimer=setTimeout(()=>mock.state='Ready',Number(button.dataset.ms));
          return {ok:true};
        }
        if(mode===5||mode===6){
          mock.state=mode===5?'Squat once':'Squat loop';
          if(mode===5)demoTimer=setTimeout(()=>mock.state='Ready',2600);
          return {ok:true};
        }
        const walking=mode===4;
        mock.state=walking?'Walking':['Moving to standing','Moving to Lunge 1','Moving to Lunge 2'][Number(data.mode)-1];
        if(walking){
          const stepMs=Number(data.speed)+50;
          demoTimer=setTimeout(()=>{mock.state='Moving to standing';demoTimer=setTimeout(()=>mock.state='Ready',Number(data.snap))},Math.ceil(5000/stepMs)*stepMs);
        }else demoTimer=setTimeout(()=>mock.state='Ready',Number(data.snap));
        return {ok:true};
      }
      if(path==='/api/arm'){if(mock.armed||mock.arming)return {ok:true};mock.arming=true;mock.state='Enabling';demoTimer=setTimeout(()=>{mock.arming=false;mock.armed=true;mock.state='Ready'},900);return {ok:true}}
      if(path==='/api/relax'){clearTimeout(demoTimer);mock.arming=false;mock.armed=false;mock.state='Outputs off';return{ok:true}}
      if(path==='/api/stop'){clearTimeout(demoTimer);mock.arming=false;mock.state=mock.armed?'Ready':'Outputs off';return{ok:true}}
      if(path==='/api/play'||path==='/api/test'){
        if(!mock.armed)throw Error('Enable servo signals first');
        mock.mode=0;
        clearTimeout(demoTimer);mock.state='Moving';demoTimer=setTimeout(()=>{if(mock.state==='Moving')mock.state='Ready'},2800);return{ok:true}
      }
      if(path==='/api/pose/save'){
        if(!/^[a-z0-9 _-]{1,23}$/i.test(data.name||''))throw Error('Use 1–23 English letters, numbers, spaces, _ or -');
        if(data.name.toLowerCase()==='standing')throw Error('Standing is protected');
        const angles=data.angles.split(',').map(Number);
        if(angles.length!==16||angles.some(v=>!Number.isInteger(v)||v<0||v>180))throw Error('Invalid angles');
        let p=mock.poses.find(p=>p.name.toLowerCase()===data.name.toLowerCase());
        if(p)p.angles=angles;else{if(mock.poses.length>=14)throw Error('Maximum 14 poses');mock.poses.push({id:mock.poses.length,name:data.name,angles})}
        return{ok:true};
      }
      if(path==='/api/routine/save'){
        if(!/^[a-z0-9 _-]{1,23}$/i.test(data.name||''))throw Error('Invalid name');
        const steps=data.steps.split(';').map(v=>{const a=v.split(':').map(Number);return{pose:a[0],duration:a[1],hold:a[2]}});
        if(steps.length<1||steps.length>10||steps.some(s=>!mock.poses[s.pose]))throw Error('Invalid steps');
        let r=mock.routines.find(r=>r.name.toLowerCase()===data.name.toLowerCase());
        if(r)r.steps=steps;else{if(mock.routines.length>=10)throw Error('Maximum 10 routines');mock.routines.push({id:mock.routines.length,name:data.name,steps})}
        return{ok:true};
      }
      throw Error('Unknown request');
    }
    function nav(tab){
      document.querySelectorAll('[data-tab]').forEach(button=>{
        const selected=button.dataset.tab===tab;
        button.classList.toggle('active',selected);
        if(selected){
          button.setAttribute('aria-current','page');
          $('viewTitle').textContent=button.textContent.trim();
        }else button.removeAttribute('aria-current');
      });
      document.querySelectorAll('.tab-section').forEach(s=>s.hidden=s.id!=='tab-'+tab);
      if(tab==='builder')renderSteps();
      if(tab==='remote')refreshRemote();
      window.scrollTo(0,0);
      $('viewTitle').focus({preventScroll:true});
    }
    function el(tag,className='',text){let x=document.createElement(tag);if(className)x.className=className;if(text!==undefined)x.textContent=text;return x}
    function addAction(parent,label,handler,style='btn btn-small'){
      const b=el('button',style,label);b.type='button';b.addEventListener('click',handler);parent.appendChild(b);return b;
    }
    // The gesture thumbnails are illustrations, independent of servo commands.
    // Each list describes the two elbows and hands, feet, then the head tilt.
    const drawings={
      7:[[-21,24,-5,14],[21,24,5,14],[-11,12],0,'M56 11v-5m-9 9-4-5m22 5 4-5'],
      8:[[-23,23,-19,36],[25,10,25,-7],[-11,13],-7,'M87 11q9 4 8 14m-9-8q4 2 4 7'],
      9:[[-24,12,-36,5],[23,8,19,-7],[-20,13],8,'M23 23v-9l8-2v7m-8 4h-3m11-4h-3M87 37v-9l5 1m-5 8h-3'],
      10:[[-24,7,-32,-3],[25,16,36,16],[-13,13],0,''],
      11:[[-24,8,-38,-2],[23,4,7,6],[-15,15],16,'M22 12l-3-5m11 4 1-5M84 24l5-4'],
      12:[[-22,24,-18,36],[23,22,0,19],[-10,10],-4,'M82 23l5-5m-3 12 7-1'],
      13:[[-20,26,-6,23],[22,26,6,23],[-10,11],6,'']
    };
    function drawGesture(mode){
      const [left,right,feet,tilt,marks]=drawings[mode];
      function limb(path){
        return '<path d="'+path+'" stroke="#24365a" stroke-width="11"/><path d="'+path+'" stroke="url(#shell) #d6e5fa" stroke-width="7.5"/>';
      }
      function arm(side,[x,y,h,v]){
        return limb('M'+side*12+' 16L'+x+' '+y+' '+h+' '+v)+
          '<circle cx="'+x+'" cy="'+y+'" r="3.4" fill="#354b71"/><use href="#hand" x="'+h+'" y="'+v+'"/>';
      }
      const legs=feet.map((x,i)=>{
        const side=i?1:-1;
        return limb('M'+side*6+' 34L'+x+' 48')+
          '<use href="#mini-boot" transform="translate('+x+' 49) scale('+(-side)+' 1)"/>';
      }).join('');
      const detail=mode===10?'<path d="M24 24 16 7m76 36V23" stroke="#24365a" stroke-width="2"/><path fill="currentColor" d="M16 7 2 12l18 4Zm76 16 17 6-17 5Z"/>':
        mode===13?'<path fill="currentColor" d="M79 15c-9-9-15 3 0 11 15-8 9-20 0-11Z"/>':'';
      return '<svg aria-hidden="true" viewBox="0 0 112 88" class="drawing" fill="none" stroke-linejoin="round" stroke-linecap="round">'+
        '<ellipse cx="56" cy="81" rx="26" ry="4" fill="currentColor" opacity=".15"/>'+
        '<g transform="translate(56 27)">'+legs+'<use href="#mini-body"/>'+
        '<use href="#mini-head" transform="rotate('+tilt+')"/>'+arm(-1,left)+arm(1,right)+'</g>'+
        '<path stroke="currentColor" stroke-width="2.5" d="'+marks+'"/>'+detail+'</svg>';
    }
    function decorateMotions(){
      for(const b of document.querySelectorAll('[data-mode]')){
        const mode=Number(b.dataset.mode);
        if(mode<=6){
          b.insertAdjacentHTML('afterbegin','<svg class="icon figure" aria-hidden="true" viewBox="0 0 24 24"><use href="#m'+mode+'"/></svg>');
        }else{
          const description=b.querySelector('small');
          b.title=description.textContent;
          description.classList.add('sr-only');
          b.insertAdjacentHTML('afterbegin',drawGesture(mode));
          b.append(el('span','duration',(Number(b.dataset.ms)/1000).toFixed(1).replace(/\.0$/,'')+' s'));
        }
      }
    }
    function totalSeconds(steps){
      const milliseconds=steps.reduce((sum,step)=>sum+step.duration+step.hold,0);
      return (milliseconds/1000).toLocaleString(undefined,{maximumFractionDigits:3})+' s';
    }
    function renderLibrary(){
      $('poseCount').textContent=poses.length;$('routineCount').textContent=routines.length;
      const poseGrid=$('poseGrid'),routineGrid=$('routineGrid');poseGrid.replaceChildren();routineGrid.replaceChildren();
      if(!routines.length)routineGrid.append(el('div','empty','No routines yet. Save a few poses, then build your first one in Routine Builder.'));
      for(const r of routines){
        const card=el('article','motion-card'),title=el('h4','',r.name);
        const info=el('p','',`${r.steps.length} step${r.steps.length===1?'':'s'} · ${totalSeconds(r.steps)}`);const acts=el('div','card-actions');
        addAction(acts,'Play routine',()=>play('routine',r.id)).insertAdjacentHTML('afterbegin','<svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#play"/></svg>');
        const path=el('ol','routine-path');
        for(const step of r.steps){
          const pose=poses.find(p=>p.id===step.pose);
          path.append(el('li','',pose?.name||'Unknown pose'));
        }
        card.append(title,info,path,acts);routineGrid.appendChild(card);
      }
      for(const p of poses){
        const card=el('article','motion-card'),title=el('h4','',p.name);
        const info=el('p','',p.id===0?'Calibration reference':'16 channels');const acts=el('div','card-actions');
        addAction(acts,'Run pose',()=>play('pose',p.id)).insertAdjacentHTML('afterbegin','<svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><use href="#play"/></svg>');
        addAction(acts,'Edit',()=>{loadEditor(p);nav('editor')},'btn btn-small');
        card.append(title,info,acts);poseGrid.appendChild(card);
      }
    }
    async function loadCatalog(){
      const [p,r,limits]=await Promise.all([api('GET','/api/poses'),api('GET','/api/routines'),api('GET','/api/config')]);
      poses=p.poses||[];routines=r.routines||[];
      if(Array.isArray(limits.min)&&Array.isArray(limits.max)&&limits.min.length===16&&limits.max.length===16){jointMin=limits.min;jointMax=limits.max}
      if(!builderSteps.length&&poses.length)builderSteps=[{pose:0,duration:1200,hold:300}];
      renderLibrary();renderSteps();
    }
    // Left and right channel order from robot_mode.ino.
    const jointNames=['Foot','Ankle','Knee','Hip pitch','Hip roll','Shoulder pitch','Shoulder roll','Elbow'];
    function buildSliders(){
      const wrap=$('sliders');wrap.replaceChildren();
      let group;
      for(let i=0;i<16;i++){
        if(i%4===0){
          group=el('fieldset','channel-group');
          group.append(el('legend','',(i<8?'Left':'Right')+' · CH '+String(i).padStart(2,'0')+'–'+String(i+3).padStart(2,'0')));
          wrap.append(group);
        }
        const box=el('div','joint'),header=el('div','joint-head'),label=el('label','',jointNames[i%8]),out=el('output','',`${editorAngles[i]}°`);
        label.append(el('span','channel-id','CH '+String(i).padStart(2,'0')));
        const input=el('input');input.type='range';input.id='angle'+i;input.min=jointMin[i];input.max=jointMax[i];input.step=1;input.value=Math.min(jointMax[i],Math.max(jointMin[i],editorAngles[i]));label.htmlFor=input.id;
        input.addEventListener('input',()=>{editorAngles[i]=Number(input.value);out.textContent=input.value+'°'});
        header.append(label,out);const scale=el('div','joint-range');scale.append(el('span','',jointMin[i]+'°'),el('span','',jointMax[i]+'°'));
        box.append(header,input,scale);group.appendChild(box);
      }
    }
    function loadEditor(p){editorAngles=[...p.angles];$('poseName').value=p.id===0?'':p.name;buildSliders();showToast(`Loaded ${p.name} into editor (no movement sent)`)}
    function renderTiming(){
      const valid=builderSteps.length>0 && builderSteps.every(s=>
        Number.isInteger(s.duration) && s.duration>=300 && s.duration<=6000 &&
        Number.isInteger(s.hold) && s.hold>=0 && s.hold<=4000);
      $('timeline').hidden=!valid;
      const track=$('timingTrack');
      track.replaceChildren();
      if(!valid)return;
      $('timingTotal').textContent=totalSeconds(builderSteps)+' total';
      for(const step of builderSteps){
        const segment=el('span','timeline-step');
        segment.style.flexGrow=step.duration+step.hold;
        const move=el('span','move-segment'),wait=el('span','wait-segment');
        move.style.flexGrow=step.duration;
        wait.style.flexGrow=step.hold;
        segment.append(move,wait);
        track.append(segment);
      }
    }
    function renderSteps(){
      renderTiming();
      const wrap=$('stepList');wrap.replaceChildren();
      if(!poses.length){wrap.append(el('div','empty','Create a pose first'));return}
      builderSteps.forEach((s,index)=>{
        const row=el('div','step-row'),num=el('span','step-num',String(index+1));
        const poseBox=el('div','step-pose'),poseLabel=el('label','','Saved pose'),select=el('select');
        poses.forEach(p=>{const opt=el('option','',p.name);opt.value=p.id;select.appendChild(opt)});select.value=String(s.pose);select.onchange=()=>s.pose=Number(select.value);
        select.id='step-pose-'+index;poseLabel.htmlFor=select.id;
        poseBox.append(poseLabel,select);
        const durationBox=el('div','step-duration'),durationLabel=el('label','','Move (ms)'),duration=el('input');duration.type='number';duration.min=300;duration.max=6000;duration.step=100;duration.value=s.duration;duration.oninput=()=>{s.duration=duration.valueAsNumber;renderTiming()};duration.id='step-move-'+index;durationLabel.htmlFor=duration.id;durationBox.append(durationLabel,duration);
        const holdBox=el('div','step-hold'),holdLabel=el('label','','Wait (ms)'),hold=el('input');hold.type='number';hold.min=0;hold.max=4000;hold.step=100;hold.value=s.hold;hold.oninput=()=>{s.hold=hold.valueAsNumber;renderTiming()};hold.id='step-wait-'+index;holdLabel.htmlFor=hold.id;holdBox.append(holdLabel,hold);
        const remove=el('button','btn btn-small btn-danger step-remove','×');remove.title='Remove step '+(index+1);remove.setAttribute('aria-label',remove.title);remove.type='button';remove.onclick=()=>{builderSteps.splice(index,1);renderSteps()};
        row.append(num,poseBox,durationBox,holdBox,remove);wrap.appendChild(row);
      });
      if(!builderSteps.length)wrap.append(el('div','empty','Add a step to begin your routine.'));
    }
    function validName(input){const x=input.trim();if(!/^[A-Za-z0-9 _-]{1,23}$/.test(x))throw Error('Use 1–23 English letters, numbers, spaces, _ or - for the name');return x}
    let remote=null, editKey='', irBusy=false, irPolling=false, irRequest=0, irListVersion='';
    const gestures=Array.from(document.querySelectorAll('.gestures [data-mode]'),b=>({
      id:Number(b.dataset.mode), name:b.querySelector('span').textContent
    }));
    function irNotice(text,error=false){
      $('irNotice').textContent=text;
      $('irNotice').classList.toggle('error',error);
    }
    function movementLabel(m) {
      if(m.action==='stop')return 'Stop';
      const items=m.action==='gesture'?gestures:m.action==='pose'?poses:routines;
      const item=items.find(item=>item.id===m.id);
      return m.action+' · '+(item?.name || 'ID '+m.id);
    }
    function editRemote(key) {
      editKey=key;
      irNotice('');
      const m=remote.mappings.find(m=>m.key===key);
      const otherStop=remote.mappings.some(item=>item.action==='stop' && item.key!==key);
      const select=$('irAction');
      select.replaceChildren(new Option('Stop','stop'));
      if(otherStop){
        for(const [kind,items] of [['gesture',gestures],['pose',poses],['routine',routines]]) {
          for(const item of items)select.add(new Option(kind+' · '+item.name,kind+'/'+item.id));
        }
      }
      if(m && m.action!=='stop')select.value=m.action+'/'+m.id;
      $('irEditor').hidden=false;
      $('irCancel').hidden=false;
      $('irPrompt').textContent=otherStop?'Choose an action for '+key+'.':
        'Save '+key+' as Stop first. Then learn a different button for a movement.';
    }
    async function refreshRemote() {
      if($('tab-remote').hidden || irBusy || irPolling)return;
      if(preview){
        $('irReceiver').textContent='The offline demo cannot receive IR signals.';
        $('irGuide').hidden=false;
        $('irPrompt').textContent='';
        return;
      }
      const request=++irRequest;
      irPolling=true;
      try {
        const state=await api('GET','/api/ir');
        if(request!==irRequest)return;
        if(remote?.learning && !state.learning && remote.revision!==state.revision){
          irNotice('Learning ended or expired. Check the assignments below before trying again.',true);
        }
        if(!remote || remote.revision!==state.revision)editKey='';
        remote=state;
        $('irReceiver').textContent='Listening on GPIO '+state.pin;
        $('irEvent').textContent=state.event?'Last press · '+state.event:'';
        $('irLast').textContent=state.last;
        $('irLearn').disabled=state.learning;
        $('irGuide').hidden=state.learning||state.mappings.length>0;
        const stops=state.mappings.filter(m=>m.action==='stop').length;
        const version=JSON.stringify(state.mappings.map(m=>[m,movementLabel(m)]))+state.learning;
        if(irListVersion!==version){
          irListVersion=version;
          const list=$('irList');
          list.replaceChildren();
          if(!state.mappings.length)list.append(el('p','empty','No buttons assigned.'));
          for(const m of state.mappings){
            const card=el('article','motion-card'), buttons=el('div','card-actions');
            const label=movementLabel(m)+(m.valid?'':' · Movement changed. Reassign to enable.');
            addAction(buttons,'Edit',()=>editRemote(m.key)).disabled=state.learning;
            const required=m.action==='stop' && stops===1 && state.mappings.length>1;
            addAction(buttons,'Unassign',()=>changeRemote('unassign',{key:m.key})).disabled=state.learning||required;
            card.append(el('h4','',m.key),el('p','',label),buttons);
            list.append(card);
          }
        }
        if(state.captured && state.captured!==editKey)editRemote(state.captured);
        if(!editKey){
          $('irEditor').hidden=true;
          $('irCancel').hidden=!state.learning;
          $('irPrompt').textContent=state.learning?'Tap a button within 60 seconds. Playback is paused until you save or cancel.':
            !stops?'Learn an easy-to-reach Stop button first.':
            'Stop is assigned. Learn another button for a movement. Playback requires all servo signals enabled.';
        }
      }catch(e){
        if(request!==irRequest)return;
        $('irGuide').hidden=true;
        remote=null; editKey=''; irListVersion='';
        $('irReceiver').textContent='Receiver status unavailable';
        $('irLast').textContent=''; $('irEvent').textContent=''; $('irPrompt').textContent=e.message;
        $('irEditor').hidden=true; $('irCancel').hidden=true; $('irLearn').disabled=true;
        $('irList').replaceChildren();
      }finally{if(request===irRequest)irPolling=false}
    }
    async function changeRemote(operation,data={}) {
      if(!remote || irBusy || preview)return;
      ++irRequest;
      irPolling=false;
      irBusy=true;
      const revision=remote.revision;
      irNotice('');
      $('irSave').disabled=true;
      try {
        const reply=await api('POST','/api/ir/'+operation,{...data,revision});
        if(reply.ok!==true)throw Error('No confirmation from the ESP32. Check the assignment list.');
        remote.learning=false;
        editKey='';
        if(operation==='assign')irNotice('Saved '+data.key+' for '+movementLabel({...data,id:Number(data.id)})+'.');
        if(operation==='unassign')irNotice('Button unassigned.');
      }catch(e){irNotice(e.message,true)}
      finally{irBusy=false;$('irSave').disabled=false;await refreshRemote()}
    }
    async function play(kind,id){
      try{await api('POST','/api/play',{kind,id});showToast(preview?'Playing offline demo':'Motion sent to robot');await refreshStatus()}
      catch(err){friendlyError(err)}
    }
    async function refreshStatus(){
      let active=0, enabled=false;
      try{
        const s=await api('GET','/api/status');
        lastStatus=s;
        enabled=s.armed&&!s.arming;
        active=s.mode;
        if(!preview)$('connection').classList.add('online');
        $('connectionText').textContent=preview?'Offline demo':'ESP32 connected';
        $('stateValue').textContent=s.state||'Ready';
        $('enableBtn').disabled=s.armed||s.arming;
        $('enableText').textContent=s.arming?'Enabling...':s.armed?'Signals enabled':'Enable servo signals';
      }catch(err){
        $('connection').classList.remove('online');
        $('connectionText').textContent='Not connected';
        $('stateValue').textContent='Offline';
        $('enableBtn').disabled=false;
      }
      $('stateValue').classList.toggle('ready',enabled);
      $('gestureHint').hidden=enabled;
      document.querySelectorAll('[data-mode]').forEach(b=>{
        b.disabled=!enabled;
        b.classList.toggle('playing',Number(b.dataset.mode)===active);
      });
    }
    async function action(path,label,confirmText){
      if(confirmText&&!confirm(confirmText))return;
      try{await api('POST',path);showToast(label);await refreshStatus()}catch(e){friendlyError(e)}
    }
    async function runMode(mode){
      const data={mode};
      if(Number(mode)<=4){
        for(const input of [$('snapMs'),$('walkMs')]){
          if(!input.checkValidity()){
            input.closest('details').open=true;
            input.reportValidity();
            return;
          }
        }
        data.snap=$('snapMs').value;
        data.speed=$('walkMs').value;
      }
      try{
        await api('POST','/api/mode',data);
        await refreshStatus();
      }catch(err){friendlyError(err)}
    }
    async function init(){
      decorateMotions();
      $('irLearn').onclick=()=>changeRemote('learn');
      $('irCancel').onclick=()=>{
        if(remote?.learning)return changeRemote('cancel');
        editKey='';refreshRemote();
      };
      $('irSave').onclick=()=>{
        if(!editKey || !$('irAction').value)return;
        const [action,id]=$('irAction').value.split('/');
        changeRemote('assign',{key:editKey,action,id:id??''});
      };
      setInterval(refreshRemote,900);
      document.querySelectorAll('[data-mode]').forEach(b=>b.onclick=()=>runMode(b.dataset.mode));
      if(preview){$('connectionText').textContent='Offline demo';$('connection').title='Simulated controls. No hardware connection.'}
      document.querySelectorAll('[data-tab]').forEach(b=>b.onclick=()=>nav(b.dataset.tab));
      document.querySelectorAll('[data-go]').forEach(b=>b.onclick=()=>nav(b.dataset.go));
      $('stopTop').onclick=()=>action('/api/stop','Motion stopped.');
      $('enableBtn').onclick=()=>action('/api/arm','Enabling outputs. Support the robot during activation.',
        'Is the robot supported off the ground? Enabling outputs may cause sudden joint movement.');
      $('relaxBtn').onclick=()=>action('/api/relax','Servo signals disabled. The robot may fall without support.',
        'Disable servo signals? The robot may fall if it relies on servo torque to remain upright.');
      $('resetEditor').onclick=()=>{if(poses.length)loadEditor(poses[0])};
      $('savePose').onclick=async()=>{
        try{const name=validName($('poseName').value);await api('POST','/api/pose/save',{name,angles:editorAngles.join(',')});showToast(`Saved pose: ${name}`);await loadCatalog()}
        catch(e){friendlyError(e)}
      };
      $('testPose').onclick=async()=>{
        if(!confirm('Test these angles on the supported robot? The servos will move.'))return;
        try{await api('POST','/api/test',{angles:editorAngles.join(',')});showToast('Testing selected pose');await refreshStatus()}catch(e){friendlyError(e)}
      };
      $('addStep').onclick=()=>{if(builderSteps.length>=10){showToast('Maximum 10 steps',true);return}builderSteps.push({pose:poses[0]?.id??0,duration:1200,hold:300});renderSteps()};
      $('saveRoutine').onclick=async()=>{
        try{
          const name=validName($('routineName').value);
          if(!builderSteps.length||builderSteps.length>10)throw Error('A routine needs 1–10 steps');
          for(const s of builderSteps){if(!poses.some(p=>p.id===s.pose)||!Number.isInteger(s.duration)||s.duration<300||s.duration>6000||!Number.isInteger(s.hold)||s.hold<0||s.hold>4000)throw Error('Check all poses and timing values')}
          const steps=builderSteps.map(s=>[s.pose,s.duration,s.hold].join(':')).join(';');
          await api('POST','/api/routine/save',{name,steps});await loadCatalog();showToast(`Saved routine: ${name}`);nav('library');
        }catch(e){friendlyError(e)}
      };
      buildSliders();
      try{await loadCatalog();if(poses[0]){editorAngles=[...poses[0].angles];buildSliders()}}catch(e){friendlyError(e)}
      await refreshStatus();setInterval(refreshStatus,1200);
    }
    init();
  })();
  </script>
</body>
</html>

)ROBOT_UI_PAGE";
