const express = require('express');
const cors = require('cors');
const axios = require('axios');
const path = require('path');
const { spawn } = require('child_process');

const app = express();
const PORT = process.env.PORT || 3000;
const ML_SERVICE_URL = process.env.ML_SERVICE_URL || 'http://localhost:5001';

app.use(cors());
app.use(express.json());
app.use(express.static(path.join(__dirname, 'public')));

// ML 서비스 상태 확인
let mlServiceProcess = null;

function startMLService() {
  console.log('[Server] Starting Python ML service...');
  mlServiceProcess = spawn('python3', [path.join(__dirname, 'python/ml_service.py')], {
    stdio: 'inherit',
    detached: false
  });

  mlServiceProcess.on('error', (err) => {
    console.error('[Server] Failed to start ML service:', err.message);
  });

  mlServiceProcess.on('exit', (code) => {
    if (code !== 0) {
      console.log(`[Server] ML service exited with code ${code}, restarting in 3s...`);
      setTimeout(startMLService, 3000);
    }
  });
}

// ML 서비스 준비 대기
async function waitForMLService(retries = 10, delay = 2000) {
  for (let i = 0; i < retries; i++) {
    try {
      await axios.get(`${ML_SERVICE_URL}/health`, { timeout: 2000 });
      console.log('[Server] ML service is ready!');
      return true;
    } catch {
      console.log(`[Server] Waiting for ML service... (${i + 1}/${retries})`);
      await new Promise(r => setTimeout(r, delay));
    }
  }
  console.warn('[Server] ML service not available, will proxy anyway');
  return false;
}

// --- API Routes ---

// 주식 정보 조회
app.get('/api/stock/info', async (req, res) => {
  try {
    const { ticker } = req.query;
    if (!ticker) return res.status(400).json({ error: 'ticker is required' });

    const response = await axios.get(`${ML_SERVICE_URL}/stock/info`, {
      params: { ticker: ticker.toUpperCase() },
      timeout: 15000
    });
    res.json(response.data);
  } catch (err) {
    const msg = err.response?.data?.error || err.message;
    res.status(500).json({ success: false, error: msg });
  }
});

// 주가 히스토리 조회
app.get('/api/stock/history', async (req, res) => {
  try {
    const { ticker, period = '1y' } = req.query;
    if (!ticker) return res.status(400).json({ error: 'ticker is required' });

    const response = await axios.get(`${ML_SERVICE_URL}/stock/history`, {
      params: { ticker: ticker.toUpperCase(), period },
      timeout: 15000
    });
    res.json(response.data);
  } catch (err) {
    const msg = err.response?.data?.error || err.message;
    res.status(500).json({ success: false, error: msg });
  }
});

// 주가 예측 (LSTM)
app.post('/api/predict', async (req, res) => {
  try {
    const { ticker, futureDays = 30 } = req.body;
    if (!ticker) return res.status(400).json({ error: 'ticker is required' });

    console.log(`[Server] Prediction request for ${ticker}, ${futureDays} days`);

    const response = await axios.post(`${ML_SERVICE_URL}/predict`, {
      ticker: ticker.toUpperCase(),
      futureDays: parseInt(futureDays)
    }, { timeout: 300000 }); // 5분 타임아웃 (LSTM 학습)

    res.json(response.data);
  } catch (err) {
    const msg = err.response?.data?.error || err.message;
    console.error('[Server] Prediction error:', msg);
    res.status(500).json({ success: false, error: msg });
  }
});

// 인기 종목 목록
app.get('/api/popular', (req, res) => {
  res.json({
    stocks: [
      { ticker: 'AAPL', name: 'Apple Inc.' },
      { ticker: 'GOOGL', name: 'Alphabet Inc.' },
      { ticker: 'MSFT', name: 'Microsoft Corp.' },
      { ticker: 'AMZN', name: 'Amazon.com Inc.' },
      { ticker: 'TSLA', name: 'Tesla Inc.' },
      { ticker: 'NVDA', name: 'NVIDIA Corp.' },
      { ticker: 'META', name: 'Meta Platforms' },
      { ticker: '005930.KS', name: '삼성전자' },
      { ticker: '000660.KS', name: 'SK하이닉스' },
      { ticker: '035420.KS', name: 'NAVER' }
    ]
  });
});

// SPA fallback
app.get('*', (req, res) => {
  res.sendFile(path.join(__dirname, 'public', 'index.html'));
});

// 서버 시작
app.listen(PORT, async () => {
  console.log(`[Server] Express server running on http://localhost:${PORT}`);
  startMLService();
  await waitForMLService();
});

process.on('SIGINT', () => {
  if (mlServiceProcess) mlServiceProcess.kill();
  process.exit(0);
});
