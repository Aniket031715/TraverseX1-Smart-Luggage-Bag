#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "SmartBag_Pro_X1";
const char* password = "password123";

WebServer server(80);
HardwareSerial ArduinoSerial(2); // TX=17, RX=16

String getHTML() {
  return R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
    <title>Pro X1 Remote</title>
    <link href="https://fonts.googleapis.com/css2?family=Orbitron:wght@700&family=Space+Grotesk:wght@500&display=swap" rel="stylesheet">
    <style>
        :root {
            --bg: #02040a; --card: #0e1220; --a: #4878ff; --err: #ff4d6d;
            --glass: rgba(10,14,28,0.85); --bdr: rgba(255,255,255,0.1);
        }
        body {
            background: var(--bg); color: white; font-family: 'Space Grotesk', sans-serif;
            margin: 0; display: flex; justify-content: center; align-items: center; height: 100vh; overflow: hidden;
        }
        #app {
            width: 100%; max-width: 420px; height: 95vh; background: var(--bg);
            border-radius: 40px; border: 1px solid var(--bdr); position: relative;
            display: flex; flex-direction: column; padding: 20px; box-shadow: 0 0 50px rgba(0,0,0,0.8);
        }
        .header { text-align: center; margin-bottom: 20px; }
        .header h1 { font-family: 'Orbitron', sans-serif; font-size: 18px; letter-spacing: 2px; color: var(--a); margin: 0; }
        .header p { font-size: 10px; opacity: 0.6; letter-spacing: 1px; }

        .remote-container {
            display: grid;
            grid-template-areas: 
                "diagFL up    diagFR"
                "left   stop  right"
                "diagBL down  diagBR";
            gap: 12px; justify-content: center; margin-top: 10px;
        }

        .btn {
            width: 95px; height: 95px; border-radius: 24px; background: var(--card);
            border: 1px solid var(--bdr); display: flex; flex-direction: column; justify-content: center; align-items: center;
            cursor: pointer; transition: all 0.15s cubic-bezier(0.4, 0, 0.2, 1);
            user-select: none; -webkit-user-select: none; touch-action: none; position: relative;
        }
        .btn svg { width: 30px; height: 30px; color: white; margin-bottom: 4px; }
        .btn:active { transform: scale(0.92); background: var(--a); border-color: white; box-shadow: 0 0 25px var(--a); }
        
        .btn-stop { grid-area: stop; color: var(--err); border-color: rgba(255,77,109,0.4); font-family: 'Orbitron', sans-serif; font-size: 12px; font-weight: bold; }
        .btn-stop:active { background: var(--err); }
        
        .btn-up { grid-area: up; } .btn-down { grid-area: down; }
        .btn-left { grid-area: left; } .btn-right { grid-area: right; }
        .btn-fl { grid-area: diagFL; background: rgba(72,120,255,0.05); }
        .btn-fr { grid-area: diagFR; background: rgba(72,120,255,0.05); }
        .btn-bl { grid-area: diagBL; background: rgba(72,120,255,0.05); }
        .btn-br { grid-area: diagBR; background: rgba(72,120,255,0.05); }

        .btn-lbl { font-size: 8px; font-weight: bold; opacity: 0.7; letter-spacing: 1px; font-family: 'Orbitron'; }

        .status-panel {
            background: var(--glass); padding: 15px; border-radius: 20px; margin-top: 25px;
            border: 1px solid var(--bdr); display: flex; justify-content: space-around; align-items: center;
        }
        .stat-box { text-align: center; }
        .stat-val { font-family: 'Orbitron'; font-size: 16px; color: var(--a); }
        .stat-lab { font-size: 8px; opacity: 0.5; }
    </style>
</head>
<body>
    <div id="app">
        <div class="header">
            <h1>TRAVELER PRO X1</h1>
            <p>ADVANCED PRECISION INTERFACE</p>
        </div>

        <div class="remote-container">
            <!-- ROW 1 -->
            <div class="btn btn-fl" onclick="send('G')">
                <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><line x1="17" y1="17" x2="7" y2="7"></line><polyline points="7 17 7 7 17 7"></polyline></svg>
                <span class="btn-lbl">45&deg; FL</span>
            </div>
            <div class="btn btn-up" onmousedown="send('F')" onmouseup="send('S')" ontouchstart="send('F')" ontouchend="send('S')">
                <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><polyline points="18 15 12 9 6 15"/></svg>
                <span class="btn-lbl">FORWARD</span>
            </div>
            <div class="btn btn-fr" onclick="send('H')">
                <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><line x1="7" y1="17" x2="17" y2="7"></line><polyline points="7 7 17 7 17 17"></polyline></svg>
                <span class="btn-lbl">45&deg; FR</span>
            </div>

            <!-- ROW 2 -->
            <div class="btn btn-left" onclick="send('L')">
                <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><polyline points="15 18 9 12 15 6"/></svg>
                <span class="btn-lbl">90&deg; L</span>
            </div>
            <div class="btn btn-stop" onclick="send('S')">STOP</div>
            <div class="btn btn-right" onclick="send('R')">
                <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><polyline points="9 18 15 12 9 6"/></svg>
                <span class="btn-lbl">90&deg; R</span>
            </div>

            <!-- ROW 3 -->
            <div class="btn btn-bl" onclick="send('I')">
                <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><line x1="17" y1="7" x2="7" y2="17"></line><polyline points="17 17 7 17 7 7"></polyline></svg>
                <span class="btn-lbl">45&deg; BL</span>
            </div>
            <div class="btn btn-down" onmousedown="send('B')" onmouseup="send('S')" ontouchstart="send('B')" ontouchend="send('S')">
                <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><polyline points="6 9 12 15 18 9"/></svg>
                <span class="btn-lbl">BACKWARD</span>
            </div>
            <div class="btn btn-br" onclick="send('J')">
                <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><line x1="7" y1="7" x2="17" y2="17"></line><polyline points="7 17 17 17 17 7"></polyline></svg>
                <span class="btn-lbl">45&deg; BR</span>
            </div>
        </div>

        <div class="status-panel">
            <div class="stat-box"><div class="stat-val">100%</div><div class="stat-lab">THRUST</div></div>
            <div class="stat-box"><div class="stat-val" style="color:#36d39a">ON</div><div class="stat-lab">LINK</div></div>
            <div class="stat-box"><div class="stat-val">CORE</div><div class="stat-lab">X1</div></div>
        </div>
    </div>

    <script>
        function send(cmd) { fetch('/' + cmd); }
    </script>
</body>
</html>
)rawliteral";
}

void setup() {
  ArduinoSerial.begin(9600, SERIAL_8N1, 16, 17);
  WiFi.softAP(ssid, password);
  server.on("/", []() { server.send(200, "text/html", getHTML()); });
  server.on("/F", []() { ArduinoSerial.print('F'); server.send(200); });
  server.on("/B", []() { ArduinoSerial.print('B'); server.send(200); });
  server.on("/S", []() { ArduinoSerial.print('S'); server.send(200); });
  server.on("/L", []() { ArduinoSerial.print('L'); server.send(200); }); 
  server.on("/R", []() { ArduinoSerial.print('R'); server.send(200); }); 
  server.on("/G", []() { ArduinoSerial.print('G'); server.send(200); }); 
  server.on("/H", []() { ArduinoSerial.print('H'); server.send(200); }); 
  server.on("/I", []() { ArduinoSerial.print('I'); server.send(200); }); // New BL
  server.on("/J", []() { ArduinoSerial.print('J'); server.send(200); }); // New BR
  server.begin();
}
void loop() { server.handleClient(); }
