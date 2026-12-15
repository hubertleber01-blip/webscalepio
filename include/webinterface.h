const char webHTML[] PROGMEM = R"=====(
<!DOCTYPE html>
<html>
<head>
  <title>Webscale 4.0</title>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta http-equiv="Cache-Control" content="no-cache, no-store, must-revalidate" />
  <meta http-equiv="Pragma" content="no-cache" />
  <meta http-equiv="Expires" content="0" />
  <link href="https://www.pv2car.com/assets/5.3.3/css/bootstrap.min.css" rel="stylesheet">
  <style>
    body {
      font-family: Arial, sans-serif;
      /* background-color: #00050d; */
      /* Hellgrau */
    }

    .container {
      width: 390px;
      margin: 0 auto;
      text-align: center;
      background-color: rgb(255, 255, 255);
    }
    .container-fluid {
      background-color: rgb(255, 255, 255);
    }


    .data-box {
      background-color: rgb(231, 245, 199);
      padding: 10px;
      border-radius: 10px;
      margin-top: 30px;
      margin-bottom: 30px;
    }

    footer {
      background-color: #c5d3e0;
      color: white;
      text-align: center;
      padding: 5px 0;
      position: fixed;
      bottom: 0;
      width: 100%;
    }

    #weight.normal {
      font-size: 5rem;
    }

    #weight.smallfont {
      font-size: 2rem;
    }

    #count.counting {
      font-size: 4rem;
      /* Stückzahl größer im Zählmodus */
      font-weight: bold;
    }
  </style>
</head>

<body>

  <nav class="navbar navbar-expand-lg navbar-light bg-light">
    <div class="container-fluid">
      <a class="navbar-brand" href="#">Waagendialog</a>
      <button class="navbar-toggler" type="button" data-bs-toggle="collapse" data-bs-target="#navbarNavDropdown"
        aria-controls="navbarNavDropdown" aria-expanded="false" aria-label="Toggle navigation">
        <span class="navbar-toggler-icon"></span>
      </button>
      <div class="collapse navbar-collapse" id="navbarNavDropdown">
        <ul class="navbar-nav">
          <li class="nav-item dropdown">
            <a class="nav-link dropdown-toggle" href="#" id="navbarDropdownMenuLink" role="button"
              data-bs-toggle="dropdown" aria-expanded="false">
              Einstellungen
            </a>
            <ul class="dropdown-menu" aria-labelledby="navbarDropWaage">
              <li><a class="dropdown-item" href="#" data-bs-toggle="modal" data-bs-target="#setupModal">Waage</a></li>
              <li><a class="dropdown-item" href="#" data-bs-toggle="modal" data-bs-target="#setupWLAN">Netzwerk</a></li>
            </ul>
          </li>
        </ul>
      </div>
    </div>
  </nav>

  <div class="container">
    <h1 class="mt-5" id="scaletitle">Webscale 4.0</h1>
    <div class="data-box">
      <div class="display-1" id="weight">0.00 g</div>
      <div class="display-4 mt-2" id="count" style="display: none;">0 Stk</div>
      <div class="mt-3" id="info"></div>
      <button type="button" class="btn btn-primary mt-2" onclick="setTaraFromScale()">Tarieren</button>
      <div class="mt-2" id="dateinfo"></div>
      <div id="countscalePanel">
        <button type="button" class="btn btn-primary mt-2" onclick="setReference(1)">1 Stk</button>
        <button type="button" class="btn btn-primary mt-2" onclick="setReference(2)">2 Stk</button>
        <button type="button" class="btn btn-primary mt-2" onclick="setReference(5)">5 Stk</button>
        <button type="button" class="btn btn-primary mt-2" onclick="setReference(10)">10 Stk</button>
      </div>
    </div>
    <div class="mt-3" id="uptime">Uptime:00:00:00 min</div>
  </div>

  <div class="modal fade" id="setupModal" tabindex="-1" aria-labelledby="setupModalLabel" aria-hidden="true">
    <div class="modal-dialog">
      <div class="modal-content">
        <div class="modal-header">
          <h5 class="modal-title" id="setupModalLabel">Setup Waage</h5>
          <button type="button" class="btn-close" data-bs-dismiss="modal" aria-label="Close"></button>
        </div>
        <div class="modal-body">
          <p>Modus:</p>
          <div class="form-check">
            <input class="form-check-input" type="radio" name="mode" id="normalMode" value="normal">
            <label class="form-check-label" for="normalMode">
              Einfache Waage
            </label>
          </div>
          <div class="form-check">
            <input class="form-check-input" type="radio" name="mode" id="countingMode" value="counting" checked>
            <label class="form-check-label" for="countingMode">
              Zählwaage
            </label>
          </div>
          <div class="form-check">
            <input class="form-check-input" type="radio" name="mode" id="doseMode" value="dosing">
            <label class="form-check-label" for="normalMode">
              Dosierwaage
            </label>
          </div>
          <hr>
          <div class="mb-3">
            <label for="unit" class="form-label">Einheit:</label>
            <select class="form-select" id="unit">
                <option value="">Bitte auswählen</option>
                <option value="0.001">mg</option>
                <option value="1" selected>g</option>
                <option value="1000">kg</option>
            </select>
          </div>
          <hr>
          <div class="mb-3">
            <label for="commas" class="form-label">Kommastellen:</label>
            <select class="form-select" id="commas">
                <option value="">Bitte auswählen</option>
                <option value="1">1</option>
                <option value="2" selected>2</option>
                <option value="3">3</option>
            </select>
          </div>
          <hr>
          <p>Manuelle Taraeingabe:</p>
          <input type="number" id="tareInput" class="form-control">
          <button type="button" class="btn btn-primary mt-2" onclick="setTare()">Set Tare</button>
          <hr>
          <div class="mb-3 form-check">
            <input type="checkbox" class="form-check-input" id="taraOnReset">
            <label class="form-check-label" for="taraOnReset">Tarieren bei Neustart</label>
          </div>
          <hr>
          <p>Reference Weight (only for counting scale):</p>
          <input type="number" id="referenceWeightInput" class="form-control">
          <button type="button" class="btn btn-primary mt-2" onclick="setReferenceWeight()">Set Reference Weight</button>
        </div>
        <div class="modal-footer">
          <button type="button" class="btn btn-secondary" data-bs-dismiss="modal" onclick="rebootScale()">Reboot</button>
          <button type="button" class="btn btn-secondary" data-bs-dismiss="modal">Close</button>
          <button type="button" class="btn btn-primary" onclick="saveSettings()">Save</button>
        </div>
      </div>
    </div>
  </div>

  <div class="modal fade" id="setupWLAN" tabindex="-1" aria-labelledby="setupModalLabel" aria-hidden="true">
    <div class="modal-dialog">
      <div class="modal-content">
        <div class="modal-header">
          <h5 class="modal-title" id="setupModalLabel">Setup WLAN</h5>
          <button type="button" class="btn-close" data-bs-dismiss="modal" aria-label="Close"></button>
        </div>
        <div class="modal-body">
          <p>SSID:</p>
          <input type="text" id="inputSSID" class="form-control">
          <hr>
          <p>Passwort:</p>
          <input type="text" id="inputPassword" class="form-control">
          <hr>
        </div>
        <div class="modal-footer">
          <button type="button" class="btn btn-secondary" data-bs-dismiss="modal">Close</button>
          <button type="button" class="btn btn-primary" onclick="saveWLANSettings()">Save</button>
        </div>
      </div>
    </div>
  </div>

  <footer>
    <div class="container">
      <p>&copy; 2025 BoxElektronik</p>
    </div>
  </footer>

  <script src="https://cdn.jsdelivr.net/npm/bootstrap@5.3.3/dist/js/bootstrap.bundle.min.js"
    integrity="sha384-YvpcrYf0tY3lHB60NNkmXc5s9fDVZLESaAA55NDzOxhy9GkcIdslK1eN7N6jIeHz"
    crossorigin="anonymous"></script>
  <script>
    const baseURL = "/api"; // Variable für die BaseURL der API-Aufrufe
    var lastweigth = 0.0;
    
    function updateData() {
      fetch(baseURL + '/scale')
        .then(response => response.json())
        .then(data => {
          const weightElement = document.getElementById('weight');
          weightElement.textContent = data.weight + ' g';
          document.getElementById('dateinfo').textContent = data.time;
          document.getElementById('uptime').textContent = "Uptime:" + data.uptime + " min";
          lastweigth = data.weight;
          if (data.mode == 1) {
            document.getElementById('scaletitle').textContent = 'Zählwaage';
            
            weightElement.classList.remove('normal');
            weightElement.classList.add('smallfont');
            document.getElementById('count').style.display = 'block';
            document.getElementById('count').classList.add('counting'); // Stückzahl hervorheben
            document.getElementById('count').textContent = data.count + ' Stk';
            document.getElementById('info').textContent = 'Manuelle Tara: ' + data.tare + ' g, Referenz: ' + data.referenceWeight + ' g';
            toggleDiv ( "countscalePanel", true );
          } else {
            document.getElementById('scaletitle').textContent = 'Waage';
            weightElement.classList.remove('smallfont');
            weightElement.classList.add('normal'); // Gewicht hervorheben

            document.getElementById('count').style.display = 'none';
            document.getElementById('count').classList.remove('counting');
            document.getElementById('info').textContent = 'Manuelle Tara: ' + data.tare + ' g';
            toggleDiv ( "countscalePanel", false );
          }
        })
        .catch(error => {
          console.error('Error fetching data:', error);
          document.getElementById('info').textContent = 'Error fetching data';
        });
    }

    function toggleDiv( divname, switchvisble ) {
      const adiv = document.getElementById( divname );
      if ( switchvisble ) {
        adiv.style.display = "block";
      } else {
        adiv.style.display = "none";
      }
    }

    function setReference ( stk ) {
      lastweigth
      refwg = lastweigth / stk;
      fetch(baseURL + '/setconfig?var=ReferenceWeight&value=' + refwg);
    }

    function setTare() {
      const tareValue = document.getElementById('tareInput').value;
      console.log('Tarawert senden:', tareValue);
      fetch(baseURL + '/setconfig?var=Tare&value=' + tareValue);
    }

    function setReferenceWeight() {
      const referenceWeightValue = document.getElementById('referenceWeightInput').value;
      
      console.log('Referenzgewicht senden:', referenceWeightValue);
      fetch(baseURL + '/setconfig?var=ReferenceWeight&value=' + referenceWeightValue);
    }

    function rebootScale() {
      console.log('Reboot');
      fetch(baseURL + '/reboot');
    }

    function setTaraFromScale() {
      console.log('Tarieren');
      fetch(baseURL + '/doTare');
    }

    function saveSettings() {
      const mode = document.querySelector('input[name="mode"]:checked').value;
      const commas = document.getElementById('commas').value;
      const units    = document.getElementById('unit').value;
      const taraonstart = document.getElementById('taraOnReset').checked;

      fetchstr=baseURL + '/setconfig?var=Mode&mode=' + mode + "&commas=" + commas + "&unit=" + units + "&taraonstart="+taraonstart;
      console.log('Save scale settings:', fetchstr);
      fetch(fetchstr);

      const modal = document.getElementById('setupModal');
      const modalInstance = bootstrap.Modal.getInstance(modal);
      modalInstance.hide();
    }

    function saveWLANSettings() {
      const wlanSSID = document.getElementById('inputSSID').value;
      const wlanPWD  = document.getElementById('inputPassword').value;
      
      console.log('new SSID:', wlanSSID);
      console.log('new PASSWORD:', wlanPWD);

      fetch(baseURL + '/setconfig?var=WLAN&ssid="' + wlanSSID + '"&pwd="' + wlanPWD +'"');

      const modal = document.getElementById('setupModal');
      const modalInstance = bootstrap.Modal.getInstance(modal);
      modalInstance.hide();
    }


    // Update data every 200ms
    setInterval(updateData, 200);
  </script>

</body>

</html>


)=====" ;
