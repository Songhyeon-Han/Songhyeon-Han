// ==================== State ====================
let chartInstance = null;
let currentCurrency = 'USD';

// ==================== Init ====================
document.addEventListener('DOMContentLoaded', () => {
  loadPopularStocks();
  document.getElementById('tickerInput').addEventListener('keydown', (e) => {
    if (e.key === 'Enter') startPrediction();
  });
});

async function loadPopularStocks() {
  try {
    const res = await fetch('/api/popular');
    const data = await res.json();
    const container = document.getElementById('popularStocks');
    container.innerHTML = data.stocks.map(s =>
      `<span class="popular-tag" onclick="selectTicker('${s.ticker}')" title="${s.name}">
        ${s.ticker}
      </span>`
    ).join('');
  } catch (e) {
    console.error('Failed to load popular stocks:', e);
  }
}

function selectTicker(ticker) {
  document.getElementById('tickerInput').value = ticker;
}

// ==================== Prediction ====================
async function startPrediction() {
  const ticker = document.getElementById('tickerInput').value.trim().toUpperCase();
  const futureDays = document.getElementById('futureDaysSelect').value;

  if (!ticker) {
    alert('종목 코드를 입력해주세요 (예: AAPL, TSLA, 005930.KS)');
    return;
  }

  showLoading();

  try {
    const res = await fetch('/api/predict', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ ticker, futureDays: parseInt(futureDays) })
    });

    const data = await res.json();

    if (!data.success) {
      throw new Error(data.error || '예측에 실패했습니다');
    }

    // 주식 정보도 함께 가져오기
    let stockInfo = null;
    try {
      const infoRes = await fetch(`/api/stock/info?ticker=${ticker}`);
      const infoData = await infoRes.json();
      if (infoData.success) stockInfo = infoData.data;
    } catch (e) { /* 실패해도 계속 */ }

    showResults(data, stockInfo);
  } catch (err) {
    showError(err.message);
  }
}

// ==================== UI States ====================
function showLoading() {
  hide('resultSection');
  hide('errorSection');
  show('loadingSection');

  const btn = document.getElementById('predictBtn');
  btn.disabled = true;

  const messages = [
    'Yahoo Finance에서 데이터 가져오는 중...',
    'LSTM 모델 구조 생성 중...',
    '학습 데이터 전처리 중...',
    'LSTM 모델 학습 중... (에포크 진행)',
    '미래 주가 예측 중...',
    '결과 분석 중...'
  ];
  let idx = 0;
  const textEl = document.getElementById('loadingText');
  const interval = setInterval(() => {
    textEl.textContent = messages[idx % messages.length];
    idx++;
    if (idx >= messages.length) clearInterval(interval);
  }, 15000);

  // 10초마다 메시지 변경
  let msgIdx = 0;
  const msgInterval = setInterval(() => {
    msgIdx = (msgIdx + 1) % messages.length;
    if (document.getElementById('loadingSection').classList.contains('hidden')) {
      clearInterval(msgInterval);
    } else {
      textEl.textContent = messages[msgIdx];
    }
  }, 10000);
}

function showResults(data, stockInfo) {
  hide('loadingSection');
  hide('errorSection');
  show('resultSection');

  document.getElementById('predictBtn').disabled = false;

  currentCurrency = stockInfo?.currency || 'USD';
  const fmt = (n) => formatPrice(n, currentCurrency);

  // 주식 정보
  document.getElementById('stockName').textContent = stockInfo?.name || data.ticker;
  document.getElementById('stockTicker').textContent = data.ticker;
  document.getElementById('currentPrice').textContent = fmt(data.currentPrice);
  document.getElementById('predictedPrice').textContent = fmt(data.predictedPrice);

  const changePct = data.priceChangePct;
  const changeEl = document.getElementById('priceChange');
  const predictedCard = document.getElementById('predictedCard');
  const isUp = changePct >= 0;

  changeEl.textContent = `${isUp ? '+' : ''}${fmt(data.priceChange)} (${changePct > 0 ? '+' : ''}${changePct.toFixed(2)}%)`;
  changeEl.className = `info-sub ${isUp ? 'up' : 'down'}`;
  predictedCard.style.borderColor = isUp ? 'var(--green)' : 'var(--red)';

  document.getElementById('predictedLabel').textContent = `${data.futureDays}일 후 예측가`;

  // 메트릭스
  document.getElementById('mapeValue').textContent = `${data.metrics.mape.toFixed(2)}%`;
  document.getElementById('maeValue').textContent = fmt(data.metrics.mae);
  document.getElementById('rmseValue').textContent = fmt(data.metrics.rmse);
  document.getElementById('futureDaysValue').textContent = `${data.futureDays}일`;

  // 차트
  renderChart(data);

  // 테이블
  renderTable(data.futurePredictions, data.currentPrice, currentCurrency);
}

function showError(msg) {
  hide('loadingSection');
  hide('resultSection');
  show('errorSection');
  document.getElementById('errorMessage').textContent = msg;
  document.getElementById('predictBtn').disabled = false;
}

function resetApp() {
  hide('resultSection');
  hide('errorSection');
  hide('loadingSection');
  document.getElementById('tickerInput').value = '';
  if (chartInstance) { chartInstance.destroy(); chartInstance = null; }
}

// ==================== Chart ====================
function renderChart(data) {
  if (chartInstance) { chartInstance.destroy(); chartInstance = null; }

  const ctx = document.getElementById('stockChart').getContext('2d');

  const historicalData = data.historical.map(d => ({ x: d.date, y: d.price }));
  const testData = data.testPredictions.map(d => ({ x: d.date, y: d.price }));
  const futureData = data.futurePredictions.map(d => ({ x: d.date, y: d.price }));

  // Connect last historical point to first future point
  const lastHistorical = historicalData[historicalData.length - 1];
  const futureConnected = lastHistorical ? [lastHistorical, ...futureData] : futureData;

  chartInstance = new Chart(ctx, {
    type: 'line',
    data: {
      datasets: [
        {
          label: '실제 주가',
          data: historicalData,
          borderColor: '#6c63ff',
          backgroundColor: 'rgba(108, 99, 255, 0.08)',
          borderWidth: 2,
          pointRadius: 0,
          pointHoverRadius: 4,
          fill: true,
          tension: 0.3
        },
        {
          label: '테스트 예측',
          data: testData,
          borderColor: '#f59e0b',
          backgroundColor: 'transparent',
          borderWidth: 1.5,
          borderDash: [4, 3],
          pointRadius: 0,
          pointHoverRadius: 3,
          tension: 0.3
        },
        {
          label: '미래 예측',
          data: futureConnected,
          borderColor: '#22c55e',
          backgroundColor: 'rgba(34, 197, 94, 0.08)',
          borderWidth: 2.5,
          borderDash: [6, 3],
          pointRadius: 0,
          pointHoverRadius: 4,
          fill: true,
          tension: 0.3
        }
      ]
    },
    options: {
      responsive: true,
      maintainAspectRatio: false,
      interaction: { mode: 'index', intersect: false },
      plugins: {
        legend: { display: false },
        tooltip: {
          backgroundColor: '#242836',
          borderColor: '#2e3347',
          borderWidth: 1,
          titleColor: '#94a3b8',
          bodyColor: '#e2e8f0',
          callbacks: {
            label: (ctx) => ` ${ctx.dataset.label}: ${formatPrice(ctx.parsed.y, currentCurrency)}`
          }
        }
      },
      scales: {
        x: {
          type: 'time',
          time: { unit: 'month', tooltipFormat: 'yyyy-MM-dd' },
          grid: { color: 'rgba(46,51,71,0.6)' },
          ticks: { color: '#64748b', maxTicksLimit: 8 }
        },
        y: {
          grid: { color: 'rgba(46,51,71,0.6)' },
          ticks: {
            color: '#64748b',
            callback: (v) => formatPrice(v, currentCurrency)
          }
        }
      }
    }
  });
}

// ==================== Table ====================
function renderTable(futurePredictions, currentPrice, currency) {
  const tbody = document.getElementById('predictionTableBody');
  const fmt = (n) => formatPrice(n, currency);

  tbody.innerHTML = futurePredictions.map((d, i) => {
    const prevPrice = i === 0 ? currentPrice : futurePredictions[i - 1].price;
    const change = d.price - prevPrice;
    const changePct = ((change / prevPrice) * 100).toFixed(2);
    const isUp = change >= 0;

    return `<tr>
      <td>${d.date}</td>
      <td><strong>${fmt(d.price)}</strong></td>
      <td class="${isUp ? 'up' : 'down'}">${isUp ? '+' : ''}${changePct}%</td>
      <td><span class="badge ${isUp ? 'up' : 'down'}">${isUp ? '▲ 상승' : '▼ 하락'}</span></td>
    </tr>`;
  }).join('');
}

// ==================== Helpers ====================
function formatPrice(price, currency = 'USD') {
  if (currency === 'KRW') {
    return `₩${Math.round(price).toLocaleString('ko-KR')}`;
  }
  return `$${parseFloat(price).toLocaleString('en-US', { minimumFractionDigits: 2, maximumFractionDigits: 2 })}`;
}

function show(id) { document.getElementById(id).classList.remove('hidden'); }
function hide(id) { document.getElementById(id).classList.add('hidden'); }
