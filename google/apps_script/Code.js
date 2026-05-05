/**
 * @OnlyCurrentDoc
 */

const STATUS_SHEET_NAME = 'Status';
const CONFIG_SHEET_NAME = 'Config';
const TOKEN_KEY = 'token';

function doGet(e) {
  try {
    const params = e && e.parameter ? e.parameter : {};
    const deskId = String(params.desk_id || '').trim();
    const token = String(params.token || '');

    if (!deskId) {
      return json_({ ok: false, error: 'missing_desk_id' });
    }

    const expectedToken = getConfigValue_(TOKEN_KEY);
    if (!expectedToken || token !== expectedToken) {
      return json_({ ok: false, error: 'unauthorized' });
    }

    const status = findDeskStatus_(deskId);
    if (!status) {
      return json_({ ok: false, error: 'desk_not_found' });
    }

    return json_({
      ok: true,
      desk_id: status.desk_id,
      available: status.available,
      booked_by: status.booked_by,
    });
  } catch (err) {
    console.error(err);
    return json_({ ok: false, error: 'server_error' });
  }
}

function authorize() {
  getStatusSheet_();
  getConfigSheet_();
  return 'ok';
}

function findDeskStatus_(deskId) {
  const values = getStatusSheet_().getDataRange().getValues();
  if (values.length < 2) {
    return null;
  }

  const headers = values[0].map((header) => String(header).trim().toLowerCase());
  const deskIdCol = headers.indexOf('desk_id');
  const availableCol = headers.indexOf('available');
  const bookedByCol = headers.indexOf('booked_by');

  if (deskIdCol < 0 || availableCol < 0 || bookedByCol < 0) {
    throw new Error('Status sheet must have desk_id, available, and booked_by headers.');
  }

  for (let rowIndex = 1; rowIndex < values.length; rowIndex += 1) {
    const row = values[rowIndex];
    const rowDeskId = String(row[deskIdCol] || '').trim();
    if (rowDeskId !== deskId) {
      continue;
    }

    const available = parseAvailable_(row[availableCol]);
    return {
      desk_id: rowDeskId,
      available,
      booked_by: available ? '' : String(row[bookedByCol] || '').trim(),
    };
  }

  return null;
}

function getConfigValue_(key) {
  const values = getConfigSheet_().getDataRange().getValues();
  for (let rowIndex = 0; rowIndex < values.length; rowIndex += 1) {
    if (String(values[rowIndex][0] || '').trim() === key) {
      return String(values[rowIndex][1] || '').trim();
    }
  }

  return '';
}

function getStatusSheet_() {
  return getRequiredSheet_(STATUS_SHEET_NAME);
}

function getConfigSheet_() {
  return getRequiredSheet_(CONFIG_SHEET_NAME);
}

function getRequiredSheet_(name) {
  const sheet = SpreadsheetApp.getActiveSpreadsheet().getSheetByName(name);
  if (!sheet) {
    throw new Error(`Missing sheet: ${name}`);
  }

  return sheet;
}

function parseAvailable_(value) {
  if (typeof value === 'boolean') {
    return value;
  }

  const normalized = String(value || '').trim().toLowerCase();
  return normalized === 'true' || normalized === 'yes' || normalized === 'free' || normalized === '1';
}

function json_(payload) {
  return ContentService.createTextOutput(JSON.stringify(payload))
    .setMimeType(ContentService.MimeType.JSON);
}
